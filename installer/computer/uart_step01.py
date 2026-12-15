#!/usr/bin/env python3
"""Enable the existing Dropbear SSH service through the Zigma UART console."""

import argparse
import base64
import binascii
import datetime
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import select
import tty
import time
import uuid

try:
    import termios
except ImportError:  # Windows uses pyserial below.
    termios = None

import paramiko


UNLOCK_FRAME = bytes.fromhex("05 02 00 08 22 BC 57 C1 3C C7 CC A4 91 9A 0A")
MARKER = "__ZIGMA_UART_STEP01__"
VERSION_FILE = Path(__file__).resolve().parents[1] / 'VERSION'


def log(message):
    print('[UART-STEP01] ' + message, flush=True)


def package_version():
    try:
        return VERSION_FILE.read_text().strip()
    except OSError:
        return 'unknown'


def configure_serial(fd, raw=False):
    if raw:
        tty.setraw(fd)
    settings = termios.tcgetattr(fd)
    if raw:
        # UART consoles must not translate newlines or interpret flow control.
        settings[0] = 0
        settings[1] = 0
        settings[3] = 0
    settings[2] &= ~(termios.CSIZE | termios.PARENB | termios.CSTOPB |
                     getattr(termios, 'CRTSCTS', 0))
    settings[2] |= termios.CS8 | termios.CREAD | termios.CLOCAL
    settings[4] = termios.B115200
    settings[5] = termios.B115200
    settings[6][termios.VMIN] = 1
    settings[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, settings)


class UartShell:
    def __init__(self, path, timeout):
        self.path, self.timeout, self.buffer = path, timeout, bytearray()
        self.last_output = ''
        self.fd = None
        self.serial = None

    def __enter__(self):
        try:
            if os.name == 'nt':
                try:
                    import serial
                except ImportError as exc:
                    raise RuntimeError('Install pyserial in the installer environment') from exc
                self.serial = serial.Serial(self.path, 115200, timeout=0.1)
            else:
                self.fd = os.open(self.path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
                configure_serial(self.fd)
            log('UART opened at 115200 8N1: ' + str(self.path))
            log('Sending root unlock frame.')
            self.write(UNLOCK_FRAME)
            self._read_prompt()
            if self.fd is not None:
                configure_serial(self.fd, raw=True)
            return self
        except Exception:
            self.last_output = bytes(self.buffer).decode(errors='replace')
            self.__exit__(None, None, None)
            raise

    def __exit__(self, *_):
        if self.serial is not None:
            self.serial.close()
        if self.fd is not None:
            os.close(self.fd)

    def write(self, data):
        if self.serial is not None:
            self.serial.write(data)
        else:
            view = memoryview(data)
            while view:
                view = view[os.write(self.fd, view):]

    def read(self):
        if self.serial is not None:
            return self.serial.read(65536)
        if not select.select([self.fd], [], [], 0.1)[0]:
            return b''
        return os.read(self.fd, 65536)

    def _read_until(self, token):
        deadline = time.monotonic() + self.timeout
        while token not in self.buffer:
            if time.monotonic() >= deadline:
                self.last_output = bytes(self.buffer).decode(errors='replace')
                raise TimeoutError('UART did not return ' + repr(token.decode(errors='replace')))
            data = self.read()
            if data:
                self.buffer.extend(data)
        position = self.buffer.index(token) + len(token)
        result = bytes(self.buffer[:position])
        del self.buffer[:position]
        return result

    def _read_prompt(self):
        for attempt in range(2):
            log('Waiting for the root prompt (attempt {}/2, timeout={}s).'.format(
                attempt + 1, self.timeout))
            deadline = time.monotonic() + self.timeout
            next_notice = time.monotonic() + 2
            while time.monotonic() < deadline:
                # Accept the vendor prompt with or without a trailing space
                # ("/ # ", "/ #", or a bare "#").
                if re.search(rb'(?:^|[\r\n])[^\r\n]*#[ \t]*(?:$|[\r\n])', self.buffer):
                    hash_pos = self.buffer.rfind(b'#')
                    del self.buffer[:hash_pos + 1]
                    while self.buffer[:1] in (b' ', b'\t'):
                        del self.buffer[:1]
                    return
                if re.search(rb'(?:^|[\r\n])[^\r\n]*>[ \t]*(?:$|[\r\n])', self.buffer):
                    # Some UART bridges expose the binary unlock frame to the
                    # shell, leaving it at PS2. Abort that incomplete line.
                    self.write(b'\x03\n')
                    self.buffer.clear()
                data = self.read()
                if data:
                    self.buffer.extend(data)
                elif time.monotonic() >= next_notice:
                    elapsed = int(self.timeout - max(0, deadline - time.monotonic()))
                    log('Still waiting for the root prompt ({}/{}s).'.format(
                        min(elapsed, int(self.timeout)), int(self.timeout)))
                    next_notice += 2
            if attempt == 0:
                # A stale console line or a bridge that was opened mid-line
                # can consume the first unlock. Retry once, visibly bounded.
                self.write(b'\x03\n')
                self.buffer.clear()
                log('No prompt yet; sending Ctrl-C and retrying unlock once.')
                self.write(UNLOCK_FRAME)
        tail = bytes(self.buffer[-512:]).decode(errors='replace')
        raise TimeoutError('UART root prompt was not received after unlock; '
                           'last UART bytes: ' + repr(tail))

    def _run_line(self, command):
        token = (MARKER + uuid.uuid4().hex).encode()
        wrapped = command + '\nprintf \'\\n%s:%s\\n\' ' + token.decode() + ' "$?"\n'
        self.write(wrapped.encode() + b'\n')
        # The shell may echo the marker before printing the command result;
        # consume token-terminated lines until the numeric status is seen.
        output = b''
        while True:
            output += self._read_until(token)
            output += self._read_until(b'\n')
            normalized = output.replace(b'\r\n', b'\n')
            match = re.search(re.escape(token) + rb':([0-9]+)', normalized)
            if match:
                break
        result = int(match.group(1))
        text = normalized[:match.start()].decode(errors='replace')
        if result:
            self.last_output = text
            raise RuntimeError('UART command failed (' + str(result) + '): ' + text[-600:])
        self.last_output = text
        return text

    def run(self, command):
        # A multiline heredoc is fragile on UART/PTY bridges and long single
        # lines exceed the target TTY input queue.  Upload a compressed payload
        # in short append commands, then hex-decode and execute it remotely.
        if '\n' in command:
            compressed = gzip.compress(command.encode(), compresslevel=9)
            uu = b'begin 600 zigma\n' + b''.join(
                binascii.b2a_uu(compressed[offset:offset + 45])
                for offset in range(0, len(compressed), 45)
            ) + b'`\nend\n'
            remote = '/tmp/.zigma-step01.payload'
            log('Uploading the signed bootstrap payload over UART ({} chunks).'.format(
                len(uu.splitlines())))
            output = self._run_line(': > ' + remote)
            chunks = uu.splitlines()
            for index, raw_line in enumerate(chunks, 1):
                piece = raw_line.decode('ascii')
                quoted = "'" + piece.replace("'", "'\\''") + "'"
                output += self._run_line("printf '%s\\n' " + quoted + ' >> ' + remote)
                if index == len(chunks) or index % 20 == 0:
                    log('UART payload upload: {}/{} chunks.'.format(index, len(chunks)))
            log('Executing the remote bootstrap and collecting its report.')
            output += self._run_line(
                'if uudecode -o - ' + remote + ' | gzip -d | sh; '
                'then rc=0; else rc=$?; fi; rm -f ' + remote + '; '
                'test "$rc" -eq 0')
            return output
        return self._run_line(command)


def bootstrap_script(public_key):
    digest = hashlib.sha256((public_key + '\n').encode()).hexdigest()
    return f'''set -eu
test "$(id -u)" = 0
test -x /usr/sbin/dropbear
report_action() {{
 printf 'ZIGMA_ACTION id=%s action=%s status=%s path=%s sha256=%s\\n' "$1" "$2" "$3" "${{4:--}}" "${{5:--}}"
}}
report_component() {{
 if test -f "$2"; then
  printf 'ZIGMA_COMPONENT name=%s status=present path=%s sha256=%s\\n' "$1" "$2" "$(sha256sum "$2" | cut -d ' ' -f 1)"
 else
  printf 'ZIGMA_COMPONENT name=%s status=missing path=%s sha256=-\\n' "$1" "$2"
 fi
}}
report_action 1 validate_dropbear verified /usr/sbin/dropbear "$(sha256sum /usr/sbin/dropbear | cut -d ' ' -f 1)"
guard_path() {{
 if test -L "$1"; then
  printf 'ZIGMA_FAILURE stage=path_guard path=%s reason=symlink target=%s\\n' "$1" "$(readlink "$1" 2>/dev/null || printf '?')"
  return 1
 fi
}}
guard_path /root/.ssh
guard_path /root/etc/init.d
guard_path /root/etc/dropbear
umask 077
stage=$(mktemp -d /tmp/zigma-step01.XXXXXX)
cleanup() {{ rm -f "$stage/authorized_keys" "$stage/S98dropbear"; rmdir "$stage" 2>/dev/null || :; }}
trap cleanup EXIT
cat > "$stage/authorized_keys" <<'ZGIMA_PUBLIC_KEY'
{public_key}
ZGIMA_PUBLIC_KEY
cat > "$stage/S98dropbear" <<'ZGIMA_START_SCRIPT'
#!/bin/sh
# zigma-modular-ssh-v1
case "${{1:-}}" in
 start|restart|reload)
  test -s /root/.ssh/authorized_keys || exit 1
  pidof dropbear >/dev/null 2>&1 && exit 0
  /usr/sbin/dropbear -R -s -g -j -k -p 22 9>&-
 ;;
 stop) :;;
 *) exit 2;;
esac
ZGIMA_START_SCRIPT
chmod 600 "$stage/authorized_keys"
chmod 700 "$stage/S98dropbear"
test "$(sha256sum "$stage/authorized_keys" | cut -d ' ' -f 1)" = "{digest}"
mkdir -p /root/.ssh /root/etc/dropbear
chmod 700 /root/.ssh /root/etc/dropbear
if test -e /root/.ssh/authorized_keys; then
  test ! -L /root/.ssh/authorized_keys
  test "$(sha256sum /root/.ssh/authorized_keys | cut -d ' ' -f 1)" = "{digest}"
  key_status=verified
else
  cp "$stage/authorized_keys" /root/.ssh/authorized_keys.zigma-new
  chmod 600 /root/.ssh/authorized_keys.zigma-new
  mv /root/.ssh/authorized_keys.zigma-new /root/.ssh/authorized_keys
  key_status=created
fi
report_action 2 authorized_key "$key_status" /root/.ssh/authorized_keys "$(sha256sum /root/.ssh/authorized_keys | cut -d ' ' -f 1)"
if test -e /root/etc/init.d/S98dropbear; then
  test ! -L /root/etc/init.d/S98dropbear
  grep -q '^# zigma-modular-ssh-v1$' /root/etc/init.d/S98dropbear
  init_status=verified
else
  cp "$stage/S98dropbear" /root/etc/init.d/S98dropbear.zigma-new
  chmod 700 /root/etc/init.d/S98dropbear.zigma-new
  mv /root/etc/init.d/S98dropbear.zigma-new /root/etc/init.d/S98dropbear
  init_status=created
fi
report_action 3 dropbear_start_script "$init_status" /root/etc/init.d/S98dropbear "$(sha256sum /root/etc/init.d/S98dropbear | cut -d ' ' -f 1)"
if test ! -e /root/etc/dropbear/dropbear_ecdsa_host_key; then
  /usr/bin/dropbearkey -t ecdsa -f /root/etc/dropbear/dropbear_ecdsa_host_key
  hostkey_status=created
else
  hostkey_status=present
fi
report_action 4 host_key "$hostkey_status" /root/etc/dropbear/dropbear_ecdsa_host_key "$(sha256sum /root/etc/dropbear/dropbear_ecdsa_host_key | cut -d ' ' -f 1)"
/root/etc/init.d/S98dropbear start
sync
test -s /root/.ssh/authorized_keys
test "$(sha256sum /root/.ssh/authorized_keys | cut -d ' ' -f 1)" = "{digest}"
test -n "$(pidof dropbear)"
report_action 5 start_dropbear verified /usr/sbin/dropbear -
printf 'ZIGMA_PLATFORM kernel_release=%s arch=%s\\n' "$(uname -r)" "$(uname -m)"
report_component ygclient /root/yg/ygclient
report_component daemon /root/app_server/daemon
report_component wifi_app_server_grit /root/app_server/wifi_app_server_grit
report_component demo_rplidar /root/hoslam/demo_rplidar
report_component S70yg /root/etc/init.d/S70yg
report_component firmware_version /root/etc/firmware-version
printf 'ZIGMA_STEP01_READY mac=%s boot_id=%s\\n' "$(cat /sys/class/net/wlan0/address)" "$(cat /proc/sys/kernel/random/boot_id)"
for yg in /usr/bin/ygclient /root/app_server/ygclient /root/ygclient /root/yg/ygclient /app/ygclient; do
  if test -f "$yg"; then
    printf 'ZIGMA_YGCLIENT path=%s sha256=%s\\n' "$yg" "$(sha256sum "$yg" | cut -d ' ' -f 1)"
    break
  fi
done
'''


def create_session(session):
    reused = session.exists()
    if reused:
        if not session.is_dir():
            raise ValueError('Session path is not a directory: ' + str(session))
        private = session / 'zigma_key'
        saved_public = session / 'public_key'
        if not private.is_file() or not saved_public.is_file():
            raise ValueError('Existing session is incomplete; choose a new --session path: ' + str(session))
        key = paramiko.ECDSAKey.from_private_key_file(str(private))
        public = key.get_name() + ' ' + key.get_base64()
        if saved_public.read_text().strip() != public:
            raise ValueError('Existing session key does not match public_key: ' + str(session))
        os.chmod(session, 0o700)
        return public, True
    session.mkdir(parents=True)
    os.chmod(session, 0o700)
    # Paramiko owns the curve wrapper it passes to cryptography; using its
    # default keeps this compatible across Paramiko releases.
    key = paramiko.ECDSAKey.generate()
    private = session / 'zigma_key'
    key.write_private_key_file(str(private))
    os.chmod(private, 0o600)
    public = key.get_name() + ' ' + key.get_base64()
    (session / 'public_key').write_text(public + '\n')
    (session / 'public_key').chmod(0o644)
    (session / 'device.json').write_text(json.dumps({
        'stage': 'uart-step01', 'tty': None,
        'public_key_sha256': hashlib.sha256(public.encode()).hexdigest(),
    }, indent=2) + '\n')
    return public, False


def structured_report(output):
    """Return only the machine-readable lines emitted by the remote bootstrap."""
    return [line.strip() for line in output.replace('\r', '').splitlines()
            if line.strip().startswith(('ZIGMA_ACTION ', 'ZIGMA_COMPONENT ',
                                        'ZIGMA_PLATFORM ', 'ZIGMA_STEP01_READY ',
                                        'ZIGMA_YGCLIENT ', 'ZIGMA_FAILURE '))]


def print_report(output):
    lines = structured_report(output)
    values = {}
    for line in lines:
        kind, _, rest = line.partition(' ')
        fields = dict(item.split('=', 1) for item in rest.split() if '=' in item)
        values[kind] = fields
    ready = values.get('ZIGMA_STEP01_READY')
    if ready:
        print('Remote bootstrap: ready')
        print('  wlan0 MAC: ' + ready.get('mac', 'unreported'))
        print('  boot ID: ' + ready.get('boot_id', 'unreported'))
    elif any(line.startswith('ZIGMA_FAILURE ') for line in lines):
        print('Remote bootstrap: did not complete')
    else:
        print('Remote bootstrap: no completion marker received')
    platform = values.get('ZIGMA_PLATFORM')
    if platform:
        print('  kernel: ' + platform.get('kernel_release', 'unknown') +
              ' (' + platform.get('arch', 'unknown') + ')')
    actions = []
    components = []
    failures = []
    for line in lines:
        kind, _, rest = line.partition(' ')
        fields = dict(item.split('=', 1) for item in rest.split() if '=' in item)
        if kind == 'ZIGMA_ACTION':
            actions.append(fields)
        elif kind == 'ZIGMA_COMPONENT':
            components.append(fields)
        elif kind == 'ZIGMA_FAILURE':
            failures.append(fields)
    if failures:
        print('Remote failure:')
        for item in failures:
            print('  stage={stage}; path={path}; reason={reason}; target={target}'.format(
                stage=item.get('stage', '?'), path=item.get('path', '-'),
                reason=item.get('reason', '?'), target=item.get('target', '-')))
    if actions:
        print('Remote changes/checks:')
        for item in actions:
            detail = item.get('path', '-')
            digest = item.get('sha256', '-')
            print('  [{id}] {action}: {status}; {path}; sha256={sha}'.format(
                id=item.get('id', '?'), action=item.get('action', '?'),
                status=item.get('status', '?'), path=detail, sha=digest))
    if components:
        print('Remote component inventory:')
        for item in components:
            print('  {name}: {status}; {path}; sha256={sha}'.format(
                name=item.get('name', '?'), status=item.get('status', '?'),
                path=item.get('path', '?'), sha=item.get('sha256', '-')))
    ygclient = values.get('ZIGMA_YGCLIENT')
    has_component_ygclient = any(item.get('name') == 'ygclient' and
                                 item.get('status') == 'present'
                                 for item in components)
    if ygclient and not has_component_ygclient:
        print('  ygclient: ' + ygclient.get('path', 'unknown path'))
        print('  ygclient SHA-256: ' + ygclient.get('sha256', 'unreported'))
    elif not has_component_ygclient:
        print('  ygclient: not found in the standard paths')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('device', help='UART device or COM port')
    parser.add_argument('--session', type=Path)
    parser.add_argument('--timeout', type=float, default=15)
    args = parser.parse_args()
    log('Zigma Free installer ' + package_version() + ' / UART-only variant Step 01.')
    log('Purpose: enable persistent Dropbear SSH over the UART console; no full installation is performed.')
    log('Input TTY: ' + str(args.device))
    session = (args.session or Path.home() / 'Zigma' /
               ('uart-ssh-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))).expanduser().resolve()
    log('Session directory: ' + str(session))
    public, reused = create_session(session)
    log('SSH key ' + ('reused.' if reused else 'generated.') +
        ' The private key remains in the session directory.')
    metadata = json.loads((session / 'device.json').read_text())
    metadata['tty'] = args.device
    (session / 'device.json').write_text(json.dumps(metadata, indent=2) + '\n')
    shell = UartShell(args.device, args.timeout)
    try:
        with shell:
            output = shell.run(bootstrap_script(public))
        (session / 'uart-bootstrap.txt').write_text(output)
        (session / 'state').write_text('ssh_bootstrap_ready\n')
        print('UART Step 01 complete. SSH bootstrap is persistent.')
        print('Session ' + ('reused: ' if reused else 'created: ') + str(session))
        print_report(output)
        fingerprint = hashlib.sha256(public.encode()).digest()
        print('SSH key fingerprint: SHA256:' + base64.b64encode(fingerprint).decode().rstrip('='))
        print('Raw UART log: ' + str(session / 'uart-bootstrap.txt'))
        print('Next: rerun the official installer and choose “Continue UART session”,')
        print('or pass --uart-session ' + str(session) + ' to the official wizard.')
    except Exception as exc:
        partial = getattr(shell, 'last_output', '')
        if partial:
            (session / 'uart-bootstrap.txt').write_text(partial)
            print('Remote progress before failure:')
            print_report(partial)
        else:
            (session / 'uart-bootstrap.txt').write_text(
                'No remote bootstrap output was received.\n' + str(exc) + '\n')
        (session / 'state').write_text('failed\n')
        log('Step 01 FAILED. Session retained for diagnosis: ' + str(session))
        raise


if __name__ == '__main__':
    from console_output import configure_output
    configure_output()
    main()
