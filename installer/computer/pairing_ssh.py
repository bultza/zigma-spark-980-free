#!/usr/bin/env python3
"""Install through an already authenticated pairing-AP SSH connection."""

import argparse
import datetime
import hashlib
import ipaddress
import json
from pathlib import Path
import queue
import re
import shutil
import socket
import sys
import threading

import paramiko

import installer
import wizard
from nor_backup import connect, download, upload


def key_from_file(path):
    for kind in (paramiko.ECDSAKey, paramiko.RSAKey):
        try:
            return kind.from_private_key_file(str(path))
        except paramiko.SSHException:
            continue
    raise ValueError('Expected an ECDSA or RSA private key accepted by Dropbear')


def pinned_key(path, host):
    keys = paramiko.HostKeys(str(path))
    entries = keys.lookup(host)
    if not entries or len(entries) != 1:
        raise ValueError('A single pinned SSH host key is required for ' + host)
    return next(iter(entries.values()))


def local_address(host):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.connect((host, 22))
        address = sock.getsockname()[0]
    ip = ipaddress.IPv4Address(address)
    if not ip.is_private or ip.is_loopback or ip.is_link_local:
        raise ValueError('No usable pairing-AP IPv4 on the computer')
    return address


def robot_for(host, key_path, known_path, directory, ssh_port=22):
    robot = wizard.Robot(host, key_from_file(key_path), directory, port=ssh_port)
    robot.host_key = pinned_key(known_path, host)
    return robot


def uart_sessions():
    roots = (Path.home() / 'Zigma', Path('/tmp'))
    candidates = []
    for root in roots:
        patterns = ('uart-ssh-*', 'zigma-session*') if root == Path('/tmp') else ('uart-ssh-*',)
        for pattern in patterns:
            for path in root.glob(pattern):
                try:
                    ready = path.is_dir() and (path / 'state').read_text(errors='replace').strip() == 'ssh_bootstrap_ready'
                except OSError:
                    ready = False
                if ready and (path / 'zigma_key').is_file():
                    candidates.append(path.resolve())
    return sorted(set(candidates))


def choose_uart_session():
    sessions = uart_sessions()
    if not sessions:
        raise ValueError('No completed UART Step 01 session was found under ' +
                         str(Path.home() / 'Zigma'))
    print('Choose the UART Step 01 session to continue:')
    for index, session in enumerate(sessions, 1):
        print(f'{index}: {session}')
    try:
        choice = int(input('Session number: ').strip())
        session = sessions[choice - 1]
    except (ValueError, EOFError, IndexError) as exc:
        raise ValueError('Invalid UART session selection') from exc
    return session


def qemu_session(session):
    """Return whether Step 01 was run against the private QEMU UART lab."""
    try:
        device = json.loads((session / 'device.json').read_text())
        tty = str(device.get('tty', ''))
    except (OSError, ValueError):
        tty = ''
    return '/qemu-' in tty or '/attempt-' in tty or 'qemu-' in tty


def guided():
    """Interactive Step 02 entry point matching the normal installer style."""
    print('Zigma Free installer ' + installer.package_version() +
          ' / UART-only variant Step 02.')
    print('Purpose: continue a completed UART Step 01 session over pairing SSH, '
          'preflight the robot and stage Full installation.')
    sessions = uart_sessions()
    print('Detected completed UART Step 01 sessions:')
    if sessions:
        for index, session in enumerate(sessions, 1):
            print(f'  {index}: {session}')
    else:
        print('  (none)')
    print('  0: enter a session path manually')
    while True:
        try:
            choice = input('Session to use [0]: ').strip() or '0'
            number = int(choice)
            if 1 <= number <= len(sessions):
                session = sessions[number - 1]
                break
            if number == 0:
                session = Path(input('UART Step 01 session path: ').strip()).expanduser().resolve()
                break
        except (ValueError, EOFError):
            pass
        print('Invalid session selection. Choose a listed number or 0.')
    is_qemu = qemu_session(session)
    if is_qemu:
        print('QEMU UART session detected.')
        print('The QEMU runner must still be running; its lab overlay prepares the pairing AP.')
        print('This is not a physical robot pairing action.')
    else:
        print('Before continuing, put the physical robot into pairing mode:')
        print('  1. Hold POWER for about 10 seconds until the robot announces/opens ROBOT###.')
        print('  2. Connect this computer to that ROBOT### Wi-Fi network.')
        print('  3. Keep the UART-installed robot powered and press Enter here.')
        input('Press Enter when the pairing AP is connected: ')
    if is_qemu:
        print('QEMU defaults: SSH 127.0.0.1:22099; installer address 192.168.99.2.')
    host_default = '127.0.0.1' if is_qemu else '192.168.99.1'
    ssh_port_default = '22099' if is_qemu else '22'
    installer_default = '192.168.99.2' if is_qemu else 'auto'
    host = input(f'Pairing SSH host [{host_default}]: ').strip() or host_default
    ssh_port_text = input(f'SSH port [{ssh_port_default}]: ').strip() or ssh_port_default
    name = input('Robot name [Vacuum]: ').strip() or 'Vacuum'
    installer_host = input(f'Installer IP visible to the robot [{installer_default}]: ').strip()
    if not installer_host and installer_default != 'auto':
        installer_host = installer_default
    if not installer_host:
        installer_host = None
    port_text = input('Installer HTTP port [8000]: ').strip() or '8000'
    args = argparse.Namespace(
        host=host, key=None, known_hosts=None, name=name, expected_mac=None,
        session=session, port=int(port_text), ssh_port=int(ssh_port_text),
        installer_host=installer_host, installer_bind='0.0.0.0', check=False)
    print('Starting Step 02 with session ' + str(session) + '.')
    stage(args)


def pin_first_host_key(host, path, ssh_port=22):
    """Capture the host key after the physical UART bootstrap and pin it."""
    if path.exists():
        return pinned_key(path, host)
    try:
        sock = socket.create_connection((host, ssh_port), timeout=8)
    except OSError as exc:
        raise ValueError('Cannot reach pairing SSH at {}:{}; check the robot AP or '
                         'use QEMU 127.0.0.1:22099. ({})'.format(host, ssh_port, exc)) from exc
    transport = paramiko.Transport(sock)
    try:
        transport.start_client(timeout=8)
        key = transport.get_remote_server_key()
    finally:
        transport.close()
    keys = paramiko.HostKeys()
    keys.add(host, key.get_name(), key)
    keys.save(str(path))
    path.chmod(0o600)
    print('Pinned first SSH host key in ' + str(path))
    return key


def stage(args):
    root = Path(__file__).resolve().parents[1]
    wizard.verify_release(root)
    host = str(ipaddress.IPv4Address(args.host))
    uart_session = args.session.expanduser().resolve() if args.session else None
    legacy = args.key is not None or args.known_hosts is not None
    if legacy and (args.key is None or args.known_hosts is None):
        raise ValueError('--key and --known-hosts must be supplied together')
    if not legacy and uart_session is None:
        uart_session = choose_uart_session()
    if uart_session is not None:
        if not (uart_session / 'state').is_file() or (uart_session / 'state').read_text().strip() != 'ssh_bootstrap_ready':
            raise ValueError('The selected session is not a completed UART Step 01 session')
        key_path = uart_session / 'zigma_key'
        known_path = uart_session / 'known_hosts'
    else:
        key_path = args.key.expanduser().resolve(strict=True)
        known_path = args.known_hosts.expanduser().resolve(strict=True)
    if not key_path.is_file():
        raise ValueError('SSH private key must be a regular file: ' + str(key_path))
    if uart_session is None and not known_path.is_file():
        raise ValueError('known_hosts must be a regular file: ' + str(known_path))
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_-]{0,39}', args.name):
        raise ValueError('Robot name must be 1–40 safe characters')
    address = str(ipaddress.IPv4Address(args.installer_host)) if args.installer_host else local_address(host)
    bind_address = str(ipaddress.IPv4Address(args.installer_bind)) if args.installer_bind else address
    session = uart_session or (Path.home() / 'Zigma' /
                               ('pairing-ssh-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))).expanduser()
    if uart_session is None:
        if session.exists():
            raise ValueError('Session directory already exists: ' + str(session))
        wizard.private_directory(session)
    else:
        # Step 02 intentionally continues in the directory created by Step 01.
        # Reusing it must not fail with mkdir(exist_ok=False).
        if session.exists():
            if not session.is_dir():
                raise ValueError('UART session path is not a directory: ' + str(session))
            session.chmod(0o700)
        else:
            wizard.private_directory(session)
    try:
        if uart_session is None:
            shutil.copyfile(key_path, session / 'zigma_key')
            (session / 'zigma_key').chmod(0o600)
        if not known_path.exists():
            pin_first_host_key(host, known_path, args.ssh_port)
        robot = robot_for(host, session / 'zigma_key', known_path, session, args.ssh_port)
        # Authenticate and pin before reading or preparing any robot change.
        robot.command('cat /proc/sys/kernel/random/boot_id', timeout=8)
        if robot.host_key != pinned_key(known_path, host):
            raise ValueError('SSH host identity changed')
        mac = robot.command('cat /sys/class/net/wlan0/address', timeout=8).lower()
        if args.expected_mac and mac != args.expected_mac.lower():
            raise ValueError('Robot MAC differs from the expected device')
        if robot.command('test -s /root/yg/etc/wpa_supplicant.conf && echo ready', timeout=8) != 'ready':
            raise ValueError('Robot has no saved WPA configuration')
        public = robot.key.get_name() + ' ' + robot.key.get_base64()
        base = f'http://{address}:{args.port}'
        script, bundle, plan = installer.build('full', public, base, args.name, True)
        (session / 'plan.json').write_text(json.dumps(plan, indent=2) + '\n')
        (session / 'connection.txt').write_text('SSH: root@' + host + '\nPrivate key: ' +
                                                 str(session / 'zigma_key') + '\n')
        (session / 'device.json').write_text(json.dumps({'stage': 'pairing-ssh',
                                                         'pairing_host': host, 'wlan0_mac': mac,
                                                         'installer_ip': address}, indent=2) + '\n')
        # The generated script checks this exact native pair and all required components.
        with connect(robot) as client:
            temporary = robot.command('mktemp -d /tmp/zigma-pairing-check.XXXXXX')
            if not re.fullmatch(r'/tmp/zigma-pairing-check\.[A-Za-z0-9]+', temporary):
                raise ValueError('Invalid robot staging path')
            try:
                upload(client, temporary + '/install.sh', script)
                digest = hashlib.sha256(script).hexdigest()
                output = robot.command('test "$(sha256sum ' + temporary + '/install.sh | cut -d " " -f 1)" = ' +
                                       digest + ' && sh ' + temporary + '/install.sh --check',
                                       timeout=60, diagnostic='pairing-full-check')
                if 'Plan: profile=full ' not in output:
                    raise ValueError('Firmware did not qualify for the Full profile')
                if args.check:
                    print('Full preflight passed. No installation performed. Session: ' + str(session))
                    return
                print('Full preflight passed. Reading and verifying the current 32 MiB NOR twice.')
                download(robot, root / 'robot/build/free-zigma-agent-arm')
                subnet = ipaddress.ip_network(address + '/24', strict=False)
                handler = wizard.observed_handler({'/bundle.tar.gz': bundle}, queue.Queue(), subnet)
                with installer.InstallerServer((bind_address, args.port), handler,
                                               wizard.tls_context(session, address)) as server:
                    worker = threading.Thread(target=server.serve_forever, daemon=True)
                    worker.start()
                    try:
                        robot.command('sh ' + temporary + '/install.sh', timeout=240,
                                      diagnostic='pairing-full-install')
                    finally:
                        server.shutdown()
                        worker.join(timeout=5)
            finally:
                try:
                    robot.command('rm -f ' + temporary + '/install.sh; rmdir ' + temporary)
                except Exception as exc:
                    print('Temporary script cleanup needs review: ' + type(exc).__name__)
        if robot.completed_profile(plan['bundle_sha256']) != 'full':
            raise RuntimeError('Full completion marker missing; local mode was not activated')
        print('Full stack staged. NOR backup and SSH session: ' + str(session))
        print('After finding the robot home-network IP, run the launcher with activate --session and --home-ip.')
    except Exception:
        print('Session retained for diagnosis: ' + str(session))
        raise


def activate(args):
    session = args.session.expanduser().resolve(strict=True)
    plan = json.loads((session / 'plan.json').read_text())
    device = json.loads((session / 'device.json').read_text())
    host = str(ipaddress.IPv4Address(device['pairing_host']))
    home_ip = str(ipaddress.IPv4Address(args.home_ip)) if args.home_ip else None
    robot = robot_for(host, session / 'zigma_key', session / 'known_hosts', session)
    if robot.completed_profile(plan['bundle_sha256']) != 'full':
        raise ValueError('Full stack not verified; refusing activation')
    state = robot.command('/root/zigma-free/activate status', timeout=5)
    if state.strip() != 'Local mode not selected.':
        raise ValueError('Expected an inactive local mode; got ' + state)
    print('Starting the 240-second trial over pairing SSH. Switch the computer to home Wi-Fi immediately.')
    print('The host key is pinned at both addresses; the trial rolls back if acceptance fails.')
    def home_address():
        if home_ip:
            return home_ip
        print('After switching to home Wi-Fi, find the robot DHCP lease and enter its IPv4 now:', flush=True)
        return str(ipaddress.IPv4Address(input().strip()))
    url = wizard.activate(robot, allow_manual_reboot=False, verify_host=home_address)
    home_ip = url.split('/')[2].split(':')[0]
    (session / 'connection.txt').write_text('Web: ' + url + '\nSSH: root@' + home_ip +
                                             '\nPrivate key: ' + str(session / 'zigma_key') + '\n')
    print('Local mode accepted. Session: ' + str(session))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='action', required=True)
    first = sub.add_parser('stage', help='check and stage Full over existing pairing SSH')
    first.add_argument('--host', default='192.168.99.1')
    first.add_argument('--key', type=Path, help='Legacy mode: existing private SSH key')
    first.add_argument('--known-hosts', type=Path, help='Legacy mode: existing pinned host keys')
    first.add_argument('--name', default='Vacuum')
    first.add_argument('--expected-mac')
    first.add_argument('--session', type=Path)
    first.add_argument('--port', type=int, default=8000)
    first.add_argument('--ssh-port', type=int, default=22,
                       help='SSH port (default 22; QEMU loopback labs may use 22099)')
    first.add_argument('--installer-host',
                       help='Address embedded in the robot download URL (defaults to the local Wi-Fi address)')
    first.add_argument('--installer-bind', default='0.0.0.0',
                       help='Local bind address for the installer server (default 0.0.0.0)')
    first.add_argument('--check', action='store_true', help='preflight only; no installation')
    second = sub.add_parser('activate', help='verify and accept local mode at the home IP')
    second.add_argument('--session', required=True, type=Path)
    second.add_argument('--home-ip', help='Known/reserved home IP; otherwise prompted after trial starts')
    args = parser.parse_args()
    if args.action == 'stage':
        if not 1 <= args.port <= 65535:
            parser.error('Invalid port')
        if not 1 <= args.ssh_port <= 65535:
            parser.error('Invalid SSH port')
        stage(args)
    else:
        activate(args)


if __name__ == '__main__':
    from console_output import configure_output
    configure_output()
    try:
        if len(sys.argv) == 1:
            guided()
        else:
            main()
    except KeyboardInterrupt:
        print('Step 02 cancelled. The selected session was retained.')
        raise SystemExit(130)
    except Exception as exc:
        print('[ERROR] ' + str(exc))
        raise SystemExit(1)
