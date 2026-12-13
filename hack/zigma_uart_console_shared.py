#!/usr/bin/env python3
"""Shared 115200 8N1 UART console with a private local Unix socket.

One remote controller receives raw UART bytes and sends raw input. Completed
input lines are shown locally: white for local input, yellow for remote input.
Bridge notices are bright red and robot responses are bright green.
Ctrl+T disconnects the controller and disables remote access until Ctrl+T again.
Ctrl+] exits. Ctrl+[ (Escape) resends the unlock frame.
The first local Enter unlocks, unless --already-unlocked is used.
Connecting a controller never automatically sends an unlock or a command.
"""

import argparse
import codecs
from contextlib import ExitStack, suppress
import errno
import fcntl
import os
import re
import select
import signal
import socket
import sys
import termios
import time
import tty

from zigma_uart_console import UNLOCK_FRAME, configure_serial

LIMIT = 1024 * 1024
ESCAPE_DELAY = 0.15
WHITE = "\033[97m"
YELLOW = "\033[93m"
RED = "\033[91m"
GREEN = "\033[92m"
RESET = "\033[0m"


def note(message, color=RED):
    print("\r\n" + color + "[" + message + "]" + RESET,
          end="\r\n", file=sys.stderr, flush=True)


class InputDisplay:
    """Display completed command lines without echoing every keystroke twice.

    The robot's own live echo remains part of its green response stream.
    Control keys are shown immediately; this never edits the transmitted bytes.
    """

    def __init__(self, label, color):
        self.label = label
        self.color = color
        self.decoder = codecs.getincrementaldecoder("utf-8")("replace")
        self.line = ""

    def flush(self):
        if self.line:
            note(self.label + " " + self.line, self.color)
            self.line = ""

    def feed(self, data):
        for char in self.decoder.decode(data):
            if char in "\r\n":
                self.flush()
            elif char in "\b\x7f":
                self.line = self.line[:-1]
            elif char == "\t":
                self.line += "\\t"
            elif ord(char) < 32 or ord(char) == 127:
                self.flush()
                note(self.label + " " + repr(char), self.color)
            else:
                self.line += char
                if len(self.line) >= 1024:
                    self.flush()


class RobotDisplay:
    """Apply one response color, preserving split UTF-8 and ANSI sequences.

    Firmware SGR color changes are removed locally so they cannot override our
    palette. Other terminal sequences and the remote byte stream are preserved.
    """

    def __init__(self, output_fd):
        self.output_fd = output_fd
        self.decoder = codecs.getincrementaldecoder("utf-8")("replace")
        self.pending = ""

    def feed(self, data):
        text = self.pending + self.decoder.decode(data)
        self.pending = ""
        tail = re.search(r"\x1b(?:\[[0-9;:]*)?$", text)
        if tail and len(tail[0]) <= 128:
            self.pending = tail[0]
            text = text[:tail.start()]
        text = re.sub(r"\x1b\[[0-9;:]*m", "", text)
        if text:
            write_all(self.output_fd, (GREEN + text + RESET).encode("utf-8"))


def write_all(fd, data):
    view = memoryview(data)
    while view:
        view = view[os.write(fd, view):]


def console(serial_fd, server, already_unlocked):
    input_fd = sys.stdin.fileno()
    output_fd = sys.stdout.fileno()
    pending = bytearray()
    outgoing = bytearray()
    peer = None
    unlocked = already_unlocked
    remote_enabled = True
    escape_deadline = None
    local_display = InputDisplay("LOCAL TX", WHITE)
    remote_display = InputDisplay("REMOTE TX", YELLOW)
    robot_display = RobotDisplay(output_fd)

    def disconnect(reason):
        nonlocal peer
        if peer is not None:
            remote_display.flush()
            remote_display.decoder.reset()
            peer.close()
            peer = None
            # Discard remote bytes not yet submitted to the UART.
            pending.clear()
            outgoing.clear()
            note(reason + "; local keyboard active. Already sent commands continue.")

    note("115200 8N1; Ctrl+] exits; Ctrl+[ unlocks; Ctrl+T toggles remote access")
    note("Shell already unlocked" if unlocked else "Wait for debug_server; local Enter unlocks once")
    try:
        while True:
            readers = [serial_fd, input_fd, server]
            if peer is not None:
                readers.append(peer)
            writers = [serial_fd] if pending else []
            if peer is not None and outgoing:
                writers.append(peer)
            timeout = None if escape_deadline is None else max(0, escape_deadline - time.monotonic())
            readable, writable, _ = select.select(readers, writers, [], timeout)

            # Ctrl+[ and Escape are the same byte. Wait briefly for a following
            # byte so arrow/function-key sequences pass through unchanged.
            if escape_deadline is not None and input_fd not in readable:
                if time.monotonic() >= escape_deadline:
                    escape_deadline = None
                    disconnect("Local unlock requested")
                    pending.clear()
                    local_display.flush()
                    pending.extend(UNLOCK_FRAME)
                    unlocked = True
                    note("Unlock frame queued by Ctrl+[")

            # Local emergency controls take precedence over remote input.
            if input_fd in readable:
                typed = os.read(input_fd, 1024)
                if not typed or 0x1D in typed:
                    return
                for key in typed:
                    if escape_deadline is not None:
                        escape_deadline = None
                        if peer is None:
                            pending.append(0x1B)
                            local_display.feed(b"\x1b")
                    if key == 0x14:
                        remote_enabled = not remote_enabled
                        if not remote_enabled:
                            disconnect("Remote control revoked")
                        note("Remote access " + ("enabled" if remote_enabled else "disabled"))
                    elif key == 0x1B:
                        escape_deadline = time.monotonic() + ESCAPE_DELAY
                    elif peer is not None:
                        note("Remote controller owns input; Ctrl+T returns control to you")
                        break
                    elif not unlocked and key in (10, 13):
                        pending.extend(UNLOCK_FRAME)
                        unlocked = True
                        note("Unlock frame queued once")
                    else:
                        pending.append(key)
                        local_display.feed(bytes([key]))

            if server in readable:
                connection, _ = server.accept()
                connection.setblocking(False)
                if peer is not None or not remote_enabled or not unlocked or pending:
                    connection.close()
                    note("Remote connection refused: busy, disabled, or not yet unlocked")
                else:
                    local_display.flush()
                    peer = connection
                    note("Remote controller connected; input belongs to remote; Ctrl+T revokes")

            if serial_fd in readable:
                try:
                    incoming = os.read(serial_fd, 65536)
                except BlockingIOError:
                    incoming = None
                except OSError as error:
                    if error.errno not in (errno.EIO, errno.ENODEV, errno.ENXIO):
                        raise
                    note("UART disconnected: " + str(error))
                    return 1
                if incoming == b"":
                    note("UART disconnected")
                    return 1
                if incoming:
                    robot_display.feed(incoming)
                    if peer is not None:
                        outgoing.extend(incoming)
                        if len(outgoing) > LIMIT:
                            disconnect("Remote receiver too slow; stream closed, never silently truncated")

            if peer is not None and peer in readable:
                try:
                    data = peer.recv(4096)
                except BlockingIOError:
                    data = None
                except ConnectionError:
                    data = b""
                if data == b"":
                    disconnect("Remote controller disconnected")
                elif data:
                    remote_display.feed(data)
                    pending.extend(data)
                    if len(pending) > LIMIT:
                        disconnect("Remote input exceeded queue limit")

            if serial_fd in writable and pending:
                try:
                    sent = os.write(serial_fd, pending)
                    del pending[:sent]
                except BlockingIOError:
                    pass
                except OSError as error:
                    if error.errno not in (errno.EIO, errno.ENODEV, errno.ENXIO):
                        raise
                    note("UART disconnected: " + str(error))
                    return 1
            if peer is not None and peer in writable and outgoing:
                try:
                    sent = peer.send(outgoing)
                    if sent == 0:
                        disconnect("Remote connection closed")
                    else:
                        del outgoing[:sent]
                except BlockingIOError:
                    pass
                except ConnectionError:
                    disconnect("Remote connection lost")
    finally:
        local_display.flush()
        remote_display.flush()
        if peer is not None:
            peer.close()
        write_all(output_fd, RESET.encode())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("device", help="For example /dev/ttyUSB0")
    parser.add_argument("--socket", default=f"/tmp/zigma-uart-{os.getuid()}.sock")
    parser.add_argument("--already-unlocked", action="store_true",
                        help="Continue an existing shell without sending the unlock frame")
    args = parser.parse_args()
    if not sys.stdin.isatty() or not sys.stdout.isatty():
        parser.error("stdin and stdout must be interactive terminals")
    serial_fd = None
    serial_settings = None
    input_settings = termios.tcgetattr(sys.stdin.fileno())
    server = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    bound_identity = None

    def stop(signum, frame):
        raise KeyboardInterrupt

    previous_handlers = {sig: signal.signal(sig, stop) for sig in (signal.SIGTERM, signal.SIGHUP)}
    try:
        # Never unlink an existing socket: it may belong to a live console.
        old_mask = os.umask(0o177)
        try:
            server.bind(args.socket)
        finally:
            os.umask(old_mask)
        bound = os.lstat(args.socket)
        bound_identity = (bound.st_dev, bound.st_ino)
        server.listen(1)
        serial_fd = os.open(args.device, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        fcntl.flock(serial_fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        if hasattr(termios, "TIOCEXCL"):
            fcntl.ioctl(serial_fd, termios.TIOCEXCL)
        serial_settings = termios.tcgetattr(serial_fd)
        configure_serial(serial_fd)
        tty.setraw(sys.stdin.fileno(), termios.TCSANOW)
        note("Private local control socket: " + args.socket)
        return console(serial_fd, server, args.already_unlocked) or 0
    except KeyboardInterrupt:
        return 0
    except (OSError, termios.error) as error:
        note("Console error: " + str(error))
        return 1
    finally:
        def remove_owned_socket():
            if bound_identity is not None:
                try:
                    current = os.lstat(args.socket)
                    if (current.st_dev, current.st_ino) == bound_identity:
                        os.unlink(args.socket)
                except FileNotFoundError:
                    pass

        # Every cleanup runs even if another fails. In particular tcsetattr on
        # an unplugged UART raises termios.error, which is not an OSError.
        with ExitStack() as cleanup:
            for sig, handler in previous_handlers.items():
                cleanup.callback(signal.signal, sig, handler)
            cleanup.callback(remove_owned_socket)
            cleanup.callback(server.close)
            if serial_fd is not None:
                cleanup.callback(os.close, serial_fd)
            with suppress(OSError, termios.error):
                termios.tcsetattr(sys.stdin.fileno(), termios.TCSANOW, input_settings)
            if serial_fd is not None:
                with suppress(OSError, termios.error):
                    if serial_settings is not None:
                        termios.tcsetattr(serial_fd, termios.TCSANOW, serial_settings)
                with suppress(OSError):
                    if hasattr(termios, "TIOCNXCL"):
                        fcntl.ioctl(serial_fd, termios.TIOCNXCL)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
