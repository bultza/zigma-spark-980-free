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


def robot_for(host, key_path, known_path, directory):
    robot = wizard.Robot(host, key_from_file(key_path), directory)
    robot.host_key = pinned_key(known_path, host)
    return robot


def stage(args):
    root = Path(__file__).resolve().parents[1]
    wizard.verify_release(root)
    host = str(ipaddress.IPv4Address(args.host))
    key_path = args.key.expanduser().resolve(strict=True)
    known_path = args.known_hosts.expanduser().resolve(strict=True)
    if not key_path.is_file() or not known_path.is_file():
        raise ValueError('SSH key and known_hosts must be regular files')
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9_-]{0,39}', args.name):
        raise ValueError('Robot name must be 1–40 safe characters')
    address = local_address(host)
    session = (args.session or Path.home() / 'Zigma' /
               ('pairing-ssh-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))).expanduser()
    if session.exists():
        raise ValueError('Session directory already exists: ' + str(session))
    wizard.private_directory(session)
    try:
        shutil.copyfile(key_path, session / 'zigma_key')
        (session / 'zigma_key').chmod(0o600)
        robot = robot_for(host, session / 'zigma_key', known_path, session)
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
        (session / 'device.json').write_text(json.dumps({'pairing_host': host, 'wlan0_mac': mac,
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
                with installer.InstallerServer((address, args.port), handler,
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
    first.add_argument('--key', required=True, type=Path)
    first.add_argument('--known-hosts', required=True, type=Path)
    first.add_argument('--name', default='Vacuum')
    first.add_argument('--expected-mac')
    first.add_argument('--session', type=Path)
    first.add_argument('--port', type=int, default=8000)
    first.add_argument('--check', action='store_true', help='preflight only; no installation')
    second = sub.add_parser('activate', help='verify and accept local mode at the home IP')
    second.add_argument('--session', required=True, type=Path)
    second.add_argument('--home-ip', help='Known/reserved home IP; otherwise prompted after trial starts')
    args = parser.parse_args()
    if args.action == 'stage':
        if not 1 <= args.port <= 65535:
            parser.error('Invalid port')
        stage(args)
    else:
        activate(args)


if __name__ == '__main__':
    main()
