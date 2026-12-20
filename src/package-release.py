#!/usr/bin/env python3
"""Assemble deployment archives from this checkout's compiled components."""

import argparse
import hashlib
import json
import re
import runpy
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


REPO = Path(__file__).resolve().parents[1]
ARM_OUTPUTS = (
    'free-zigma-agent-arm', 'zigma-observe-arm', 'zigma-core-arm',
    'zigma-network-arm', 'zigma-area-arm', 'zigma-zones-arm',
    'zigma-maps-arm', 'zigma-options-arm', 'zigmactl',
)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write_update_manifest(root, label, components=None):
    """Describe package-owned runtime files; never include device state or boot migrations."""
    files = []

    def add(source, destination, mode, requires=None):
        path = root / source
        if not path.is_file() or path.is_symlink():
            raise ValueError(f'Missing regular update input: {source}')
        row = {'source': source, 'destination': destination, 'mode': mode}
        if requires:
            row['requires'] = requires
        files.append(row)

    for name in (*ARM_OUTPUTS, 'zigma-curl-arm'):
        destination = 'bin/zigmactl' if name == 'zigmactl' else 'runtime/' + name
        add('robot/build/' + name, destination, '0700',
            'telegram' if name == 'zigma-curl-arm' else None)
    for name in ('zigma-mode', 'zigma-mode-backend', 'zigma-free-service',
                 'zigma-cron', 'zigma-settings', 'zigma-time-sync'):
        destination = 'bin/' if name == 'zigma-time-sync' else 'runtime/'
        add('robot/src/' + name, destination + name, '0700')
    add('robot/activate.sh', 'runtime/activate', '0700')
    add('robot/src/firmware-profile.sh', 'runtime/firmware-profile.sh', '0644')
    add('robot/build/telegram-ca.pem', 'runtime/telegram-ca.pem', '0644', 'telegram')
    add('robot/build/telegram-licenses.txt', 'runtime/licenses/transport.txt', '0644', 'telegram')
    for path in sorted((root / 'web/src').iterdir()):
        add('web/src/' + path.name, 'web/' + path.name, '0644')

    catalog = json.loads((root / 'computer/known-firmware.json').read_text())
    profiles = set(catalog['variants'])
    for variant in catalog['variants'].values():
        profiles.update(component['name'] for component in variant.get('component_profiles', []))
    manifest = {
        'format_version': 1,
        'project': 'zigma-free',
        'version': label,
        'compatible_profiles': sorted(profiles),
        'checksums': 'SHA256SUMS',
        'destination_roots': {'runtime': '/root/zigma-free',
                              'web': '/root/zigma-free/src', 'bin': '/root/bin'},
        'files': sorted(files, key=lambda row: row['destination']),
        'components': components or [],
        'remove': [],
    }
    (root / 'update-manifest.json').write_text(
        json.dumps(manifest, indent=2) + '\n', encoding='utf-8')


def stage_package(root, label="dev"):
    subprocess.run([sys.executable, str(REPO / 'src/web/generate-api-docs.py'), '--check'],
                   check=True)
    subprocess.run([sys.executable, str(REPO / 'src/robot/tools/generate-update-scripts.py'), '--check'],
                   check=True)
    def copy(source, destination):
        if not source.is_file() or source.is_symlink():
            raise ValueError(f'Missing regular package input: {source}')
        target = root / destination
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)

    installer_files = {
        'computer': (
            'console_output.py', 'hosts_guard.py', 'installer.py', 'known-firmware.json',
            'nor_backup.py', 'requirements-wizard.txt', 'run-windows.cmd',
            'send_pairing.py', 'session_recovery.py', 'ssh_output.py',
            'install-from-linux.sh', 'install-from-windows.cmd',
            'upgrade-from-linux.sh', 'upgrade-from-windows.cmd', 'run-linux.sh',
            'upgrade.py', 'upgrade-transaction.sh', 'wizard.py',
            'pairing_ssh.py', 'uart_step01.py',
        ),
        'robot': (
            'activate.sh', 'configure-support.sh', 'firmware-checks.sh.in', 'install.sh.in', 'storage.sh',
            'vendor-hosts.sh', 'init/S01time', 'init/S03zigma-hostname', 'init/S04zigma-timezone',
            'init/S96ntpsync', 'init/S97crond', 'init/S98zigma-free',
            'src/firmware-profile.sh', 'src/zigma-cron', 'src/zigma-free-service', 'src/zigma-mode',
            'src/zigma-mode-backend', 'src/zigma-settings', 'src/zigma-time-sync',
        ),
    }
    for folder, names in installer_files.items():
        for name in names:
            relative = Path(folder) / name
            copy(REPO / 'installer' / relative, relative)

    for path in sorted((REPO / "installer/robot/zoneinfo").rglob("*")):
        if path.is_file():
            copy(path, Path("robot/zoneinfo") / path.relative_to(REPO / "installer/robot/zoneinfo"))

    robot = REPO / 'src/robot'
    build = robot / 'build/musl'
    transport = build / 'transport'
    for name in ARM_OUTPUTS:
        copy(build / name, Path('robot/build') / name)
    for name in ('zigma-curl-arm', 'telegram-ca.pem'):
        copy(transport / name, Path('robot/build') / name)
    for name in (*ARM_OUTPUTS, 'zigma-curl-arm'):
        binary = root / 'robot/build' / name
        if b'GLIBC_' in binary.read_bytes():
            raise ValueError(f'Unexpected glibc-linked package input: {binary.name}')

    source_hash, = re.findall(rb'^## SHA256: ([0-9a-f]{64})$',
                             (transport / 'telegram-ca.pem').read_bytes(), re.MULTILINE)
    if sha256(transport / 'certdata.txt') != source_hash.decode():
        raise ValueError('The Mozilla source does not match the packaged CA bundle')
    copy(transport / 'certdata.txt', 'third-party/certdata.txt')
    copy(transport / 'musl-1.2.6.tar.gz', 'third-party/musl-1.2.6.tar.gz')
    for name in ('README.md', 'musl-COPYRIGHT', 'GPL-3.0', 'GCC-RUNTIME-EXCEPTION', 'MPL-2.0'):
        copy(robot / 'vendor/notices' / name, Path('third-party') / name)

    notices = root / 'robot/build/telegram-licenses.txt'
    notices.write_text(
        'curl\n\n' + (transport / 'curl-LICENSE').read_text()
        + '\nMbed TLS\n\n' + (transport / 'mbedtls-LICENSE').read_text()
    )
    for name in ('cjson', 'mbedtls'):
        relative = Path('vendor') / name / 'LICENSE'
        copy(robot / relative, Path('robot') / relative)
    copy(robot / 'versions.json', 'robot/versions.json')
    web = REPO / 'src/web'
    languages = sorted(path.name for path in web.iterdir()
                       if re.fullmatch(r'lang-[a-z]{2}\.json', path.name))
    if 'lang-en.json' not in languages:
        raise ValueError('Missing English web language pack')
    for name in ('app.js', 'update.js', 'favicon.svg', 'index.html', 'api.html', 'api.css', 'openapi.json', 'nor.js', 'style.css', 'i18n.js', 'lang-sources.json', *languages, 'credits.json'):
        copy(REPO / 'src/web' / name, Path('web/src') / name)

    copy(REPO / 'LICENSE', 'LICENSE')
    build_guide = (REPO / 'installer/BUILD.md').read_text()
    build_guide = build_guide.replace(
        '(../src/README.md)',
        '(https://github.com/bultza/zigma-spark-980-free/blob/main/src/README.md)',
    )
    (root / 'BUILD.md').write_text(build_guide)
    copy(REPO / 'installer/README.md', 'README.md')
    copy(REPO / 'installer/PAIRING_DHCP_HANDOVER.md', 'PAIRING_DHCP_HANDOVER.md')
    for action in ('install', 'upgrade'):
        name = action + '-from-windows.cmd'
        (root / name).write_bytes(('@echo off\r\ncall "%~dp0computer\\' + name + '" %*\r\n').encode())
        name = action + '-from-linux.sh'
        launcher = root / name
        launcher.write_text('#!/bin/sh\nexec sh "$(dirname "$0")/computer/' + name + '" "$@"\n')
        launcher.chmod(0o755)

    uart_dir = root / 'uart-only-variant'
    for name in (
        'install-from-linux-step01-uart-ssh.sh', 'install-from-windows-step01-uart-ssh.cmd',
    ):
        copy(REPO / 'installer/uart-only-variant' / name, Path('uart-only-variant') / name)
    for name in ('install-from-linux-step01-uart-ssh.sh',):
        (uart_dir / name).chmod(0o755)

    (root / 'VERSION').write_text(label+'\n')

    # Validate the same files and versions the wizard uses to generate its payload.
    installer = runpy.run_path(str(root / 'computer/installer.py'))
    installer['build']('full', 'ecdsa-sha2-nistp256 fixture', 'http://192.0.2.1:8000',
                       'Vacuum', telegram=True)
    incoming = installer['files_for']('full', telegram=True)
    write_update_manifest(root, label, json.loads(incoming['stack/release.json'][0])['items'])
    files = sorted(path for path in root.rglob('*') if path.is_file())
    (root / 'SHA256SUMS').write_text(''.join(
        f'{sha256(path)}  {path.relative_to(root).as_posix()}\n' for path in files
    ))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--label', default='dev', help='Version or development label for the archive')
    parser.add_argument('--output-dir', type=Path, default=REPO / 'dist')
    args = parser.parse_args()
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{0,63}', args.label):
        parser.error('Invalid archive label')
    if args.label.lower() in {'1.0', 'v1.0'}:
        parser.error('V1.0 identifies the accepted historical package. Choose a new label.')

    name = f'zigma-deployment-{args.label}'
    output = args.output_dir.resolve()
    formats = {'zip': '.zip', 'gztar': '.tar.gz'}
    for suffix in formats.values():
        for ending in (suffix, suffix + '.sha256'):
            target = output / (name + ending)
            if target.exists() or target.is_symlink():
                parser.error(f'Output already exists: {target}')

    try:
        with TemporaryDirectory() as directory:
            stage = Path(directory)
            stage_package(stage / name, args.label)
            archives = [Path(shutil.make_archive(str(stage / name), kind, stage, name))
                        for kind in formats]
            output.mkdir(parents=True, exist_ok=True)
            for archive in archives:
                with (output / archive.name).open('xb') as destination, archive.open('rb') as source:
                    shutil.copyfileobj(source, destination)
                checksum = output / (archive.name + '.sha256')
                with checksum.open('x') as destination:
                    destination.write(f'{sha256(archive)}  {archive.name}\n')
                print(output / archive.name)
    except (OSError, ValueError) as error:
        parser.exit(1, f'Packaging failed: {error}\n')


if __name__ == '__main__':
    main()
