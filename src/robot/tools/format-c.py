#!/usr/bin/env python3
"""Pinned C formatting and failure-safe staged formatting. No third-party modules."""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]


def git(*args, data=None):
    return subprocess.check_output(['git', *args], cwd=ROOT, input=data)


def sources(staged=False):
    args = (['diff', '--cached', '--name-only', '--diff-filter=ACMR', '-z']
            if staged else ['ls-files', '-z'])
    names = git(*args, '--', '*.c', '*.h').split(b'\0')
    return [os.fsdecode(n) for n in names if n and
            'vendor' not in os.fsdecode(n).split('/') and
            not re.search(r'_generated\.[ch]$', os.fsdecode(n))]


def formatter():
    expected = (ROOT / '.clang-format-version').read_text().strip()
    local = ROOT / 'src/robot/build/clang-format-venv/bin/clang-format'
    command = (os.environ.get('CLANG_FORMAT') or
               (str(local) if local.is_file() else shutil.which('clang-format')) or
               str(Path.home() / '.local/bin/clang-format'))
    version = subprocess.check_output([command, '--version'], text=True)
    match = re.search(r'\bclang-format version (\d+\.\d+\.\d+)\b', version)
    if not match or match[1] != expected:
        raise ValueError(f'clang-format {expected} required; found {version.strip()!r}. '
                         'Run sh src/install-clang-format.sh.')
    return command


def formatted(command, name, data):
    # Failure raises even when the formatter emitted partial output.
    return subprocess.check_output(
        [command, '--style=file', '--assume-filename=' + str(ROOT / name)],
        input=data, cwd=ROOT)


def hook(command, names):
    changes = []
    for name in names:
        entry = git('ls-files', '--stage', '-z', '--', ':(literal)' + name).split(b'\0')[0]
        mode, old, stage = entry.split(b'\t', 1)[0].split()
        if stage != b'0':
            raise ValueError('Unmerged index entry: ' + name)
        if mode not in (b'100644', b'100755'):
            continue  # Never follow a staged symlink.
        original = git('cat-file', 'blob', old.decode())
        output = formatted(command, name, original)
        if output != original:
            path = ROOT / name
            # Preserve partially staged files, deletions and local symlinks verbatim.
            sync_worktree = (not path.is_symlink() and path.is_file() and
                             path.read_bytes() == original)
            changes.append((name, mode, output, sync_worktree))

    # Every formatter call must succeed before index or working-tree mutation.
    entries = []
    for name, mode, output, _ in changes:
        new = git('hash-object', '-w', '--stdin', data=output).strip()
        entries.append(mode + b' ' + new + b'\t' + os.fsencode(name) + b'\0')
    if entries:
        git('update-index', '-z', '--index-info', data=b''.join(entries))
    for name, _, output, sync_worktree in changes:
        if sync_worktree:
            (ROOT / name).write_bytes(output)
        print('pre-commit: reformatted staged ' + name)


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in ('format', 'check', 'hook'):
        raise ValueError('Usage: format-c.py format|check|hook')
    action = sys.argv[1]
    names = sources(staged=action == 'hook')
    if action == 'hook' and not names:
        return
    command = formatter()
    if action == 'hook':
        hook(command, names)
    elif action == 'check':
        if names:
            subprocess.run([command, '--dry-run', '--Werror', '--style=file', *names],
                           cwd=ROOT, check=True)
    else:
        changes = []
        for name in names:
            path = ROOT / name
            if path.is_symlink():
                continue
            before = path.read_bytes()
            after = formatted(command, name, before)
            if before != after:
                changes.append((path, after))
        for path, data in changes:
            path.write_bytes(data)
        print(f'Formatted {len(changes)} files.')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print('C formatting failed: ' + str(exc), file=sys.stderr)
        sys.exit(1)
