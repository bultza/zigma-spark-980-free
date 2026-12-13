"""PTY integration tests; never opens a physical serial port."""
import os
from pathlib import Path
import pty
import select
import socket
import subprocess
import sys
import tempfile
import termios
import time
import unittest
from unittest.mock import patch

from zigma_uart_console import UNLOCK_FRAME
from zigma_uart_console_shared import WHITE, YELLOW, RED, GREEN, RESET, RobotDisplay

SCRIPT = Path(__file__).with_name("zigma_uart_console_shared.py")


def receive(fd, expected):
    result = bytearray()
    deadline = time.monotonic() + 5
    while expected not in result:
        remaining = deadline - time.monotonic()
        if remaining <= 0 or not select.select([fd], [], [], remaining)[0]:
            raise AssertionError(f"Missing {expected!r}; received {bytes(result)!r}")
        data = os.read(fd, 65536)
        if not data:
            raise AssertionError("Unexpected EOF")
        result.extend(data)
    return bytes(result)


class SharedConsoleTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.path = str(Path(self.temp.name) / "control.sock")
        self.serial_master, self.serial_slave = pty.openpty()
        self.ui_master, self.ui_slave = pty.openpty()
        self.serial_settings = termios.tcgetattr(self.serial_slave)
        self.ui_settings = termios.tcgetattr(self.ui_slave)
        self.process = None
        self.clients = []

    def tearDown(self):
        for client in self.clients:
            client.close()
        if self.process is not None and self.process.poll() is None:
            self.process.terminate()
            self.process.wait(timeout=5)
        for fd in (self.serial_master, self.serial_slave, self.ui_master, self.ui_slave):
            if fd is not None:
                os.close(fd)
        self.temp.cleanup()

    def start(self, unlocked=True):
        args = [sys.executable, str(SCRIPT), os.ttyname(self.serial_slave), "--socket", self.path]
        if unlocked:
            args.append("--already-unlocked")
        self.process = subprocess.Popen(args, stdin=self.ui_slave, stdout=self.ui_slave,
                                        stderr=self.ui_slave)
        banner = receive(self.ui_master, b"Shell already unlocked" if unlocked else b"local Enter unlocks once")
        self.assertIn(RED.encode(), banner)

    def connect(self):
        client = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        client.settimeout(5)
        client.connect(self.path)
        self.clients.append(client)
        return client

    def test_remote_visibility_raw_stream_and_local_takeover(self):
        self.start()
        self.assertEqual(os.stat(self.path).st_mode & 0o777, 0o600)
        client = self.connect()
        receive(self.ui_master, b"Remote controller connected")
        self.assertFalse(select.select([self.serial_master], [], [], 0.05)[0])
        client.sendall(b"id\n")
        self.assertEqual(receive(self.serial_master, b"id\n"), b"id\n")
        receive(self.ui_master, (YELLOW + "[REMOTE TX id]" + RESET).encode())
        payload = b"\x1b[31muid=0\x1b[0m\r\n\x00\xff# "
        os.write(self.serial_master, payload)
        received = bytearray()
        while len(received) < len(payload):
            received.extend(client.recv(4096))
        self.assertEqual(received, payload)
        receive(self.ui_master, (GREEN + "uid=0\r\n\x00\ufffd# " + RESET).encode())
        second = self.connect()
        self.assertEqual(second.recv(1), b"")
        receive(self.ui_master, b"Remote connection refused")
        os.write(self.ui_master, b"\x14")
        receive(self.ui_master, b"Remote access disabled")
        self.assertEqual(client.recv(1), b"")
        os.write(self.ui_master, b"echo local\n")
        self.assertEqual(receive(self.serial_master, b"echo local\n"), b"echo local\n")
        receive(self.ui_master, (WHITE + "[LOCAL TX echo local]" + RESET).encode())
        refused = self.connect()
        self.assertEqual(refused.recv(1), b"")
        os.write(self.ui_master, b"\x1d")
        self.assertEqual(self.process.wait(timeout=5), 0)
        self.assertFalse(os.path.exists(self.path))
        self.assertEqual(termios.tcgetattr(self.ui_slave), self.ui_settings)
        self.assertEqual(termios.tcgetattr(self.serial_slave), self.serial_settings)

    def test_robot_split_colors_and_utf8_are_only_display_changes(self):
        rendered = []
        with patch("zigma_uart_console_shared.write_all", side_effect=lambda fd, data: rendered.append(data)):
            display = RobotDisplay(123)
            display.feed(b"\x1b[3")
            self.assertEqual(rendered, [])
            display.feed(b"1m\xc2")
            self.assertEqual(rendered, [])
            display.feed(b"\xa1Robot!\x1b[0")
            display.feed(b"m\r\n")
        self.assertEqual(b"".join(rendered), (GREEN + "¡Robot!" + RESET + GREEN + "\r\n" + RESET).encode())

    def test_one_shot_unlock_and_signal_cleanup(self):
        self.start(unlocked=False)
        client = self.connect()
        self.assertEqual(client.recv(1), b"")
        os.write(self.ui_master, b"\r")
        self.assertEqual(receive(self.serial_master, UNLOCK_FRAME), UNLOCK_FRAME)
        os.write(self.ui_master, b"\r")
        self.assertEqual(receive(self.serial_master, b"\r"), b"\r")
        self.process.terminate()
        self.assertEqual(self.process.wait(timeout=5), 0)
        self.assertFalse(os.path.exists(self.path))
        self.assertEqual(termios.tcgetattr(self.serial_slave), self.serial_settings)

    def test_existing_socket_is_preserved(self):
        occupied = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.clients.append(occupied)
        occupied.bind(self.path)
        inode = os.stat(self.path).st_ino
        self.process = subprocess.Popen(
            [sys.executable, str(SCRIPT), os.ttyname(self.serial_slave), "--socket", self.path],
            stdin=self.ui_slave, stdout=self.ui_slave, stderr=self.ui_slave)
        self.assertEqual(self.process.wait(timeout=5), 1)
        self.assertEqual(os.stat(self.path).st_ino, inode)
        self.assertEqual(termios.tcgetattr(self.serial_slave), self.serial_settings)

    def test_uart_unplug_cleans_socket_and_restores_terminal(self):
        self.start()
        client = self.connect()
        receive(self.ui_master, b"Remote controller connected")
        os.close(self.serial_master)
        self.serial_master = None
        self.assertEqual(self.process.wait(timeout=5), 1)
        output = receive(self.ui_master, b"UART disconnected")
        self.assertNotIn(b"Traceback", output)
        self.assertFalse(os.path.exists(self.path))
        self.assertEqual(client.recv(1), b"")
        self.assertEqual(termios.tcgetattr(self.ui_slave), self.ui_settings)

    def test_ctrl_left_bracket_repeats_unlock_and_revokes_remote(self):
        self.start(unlocked=False)
        for _ in range(2):
            os.write(self.ui_master, b"\x1b")
            self.assertEqual(receive(self.serial_master, UNLOCK_FRAME), UNLOCK_FRAME)
        client = self.connect()
        receive(self.ui_master, b"Remote controller connected")
        os.write(self.ui_master, b"\x1b")
        self.assertEqual(receive(self.serial_master, UNLOCK_FRAME), UNLOCK_FRAME)
        self.assertEqual(client.recv(1), b"")
        # Fragmented arrow sequences must not trigger the unlock shortcut.
        os.write(self.ui_master, b"\x1b")
        time.sleep(0.02)
        os.write(self.ui_master, b"[A")
        self.assertEqual(receive(self.serial_master, b"\x1b[A"), b"\x1b[A")
        os.write(self.ui_master, b"\r")
        self.assertEqual(receive(self.serial_master, b"\r"), b"\r")


if __name__ == "__main__":
    unittest.main()
