"""Integration tests use isolated Git indexes and an injected formatter process."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

REPO = Path(__file__).resolve().parents[3]


class FormatTools(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        for name in ('.githooks/pre-commit', '.clang-format-version',
                     'src/robot/tools/format-c.py', 'src/robot/Makefile'):
            target = self.root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(REPO / name, target)
        self.git('init', '-q')
        self.stub = self.root / 'formatter'
        self.stub.write_text('#!' + sys.executable + '\n' + '''
import os, pathlib, sys
if '--version' in sys.argv:
    print('clang-format version ' + os.environ.get('STUB_VERSION', '23.1.5'))
    sys.exit(0)
def fmt(data): return data.replace(b'=1', b' = 1')
if '--dry-run' in sys.argv:
    sys.exit(any(fmt(pathlib.Path(f).read_bytes()) != pathlib.Path(f).read_bytes()
                 for f in sys.argv[1:] if not f.startswith('--')))
data = sys.stdin.buffer.read()
if b'FAIL' in data:
    sys.stdout.buffer.write(b'partial output')
    sys.exit(1)
sys.stdout.buffer.write(fmt(data))
''')
        self.stub.chmod(0o755)
        self.env = {**os.environ, 'CLANG_FORMAT': str(self.stub)}

    def git(self, *args):
        return subprocess.check_output(['git', *args], cwd=self.root)

    def stage(self, name, data=b'int x=1;\n'):
        p = self.root / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        self.git('add', '--', name)
        return p

    def run_tool(self, action='hook'):
        if action == 'hook':
            args = ['sh', '.githooks/pre-commit']
        else:
            args = ['make', '-C', 'src/robot', action]
        return subprocess.run(args, cwd=self.root, env=self.env,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    def assert_failure_preserves(self, action='hook'):
        index = (self.root / '.git/index').read_bytes()
        before = {p: p.read_bytes() for p in self.root.rglob('*')
                  if p.is_file() and '.git' not in p.parts}
        p = self.run_tool(action)
        self.assertNotEqual(p.returncode, 0, p.stdout)
        self.assertEqual((self.root / '.git/index').read_bytes(), index)
        for path, data in before.items():
            self.assertEqual(path.read_bytes(), data, str(path))

    def test_partial_output_failure_leaves_entire_index_and_worktree_intact(self):
        self.stage('a.c')  # Successful first file must not be published either.
        self.stage('z.c', b'FAIL\n')
        self.assert_failure_preserves()

    def test_fully_staged_file_updates_index_and_worktree(self):
        p = self.stage('a.c')
        p.chmod(0o755)
        self.git('add', 'a.c')
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.git('show', ':a.c'), b'int x = 1;\n')
        self.assertEqual(p.read_bytes(), b'int x = 1;\n')
        self.assertTrue(self.git('ls-files', '-s', 'a.c').startswith(b'100755'))

    def test_partially_staged_file_keeps_unstaged_bytes(self):
        p = self.stage('a.c')
        p.write_bytes(b'int x=1;\nint unstaged=2;\n')
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.git('show', ':a.c'), b'int x = 1;\n')
        self.assertEqual(p.read_bytes(), b'int x=1;\nint unstaged=2;\n')

    def test_unstaged_deletion_is_not_recreated(self):
        p = self.stage('a.c')
        p.unlink()
        self.assertEqual(self.run_tool().returncode, 0)
        self.assertFalse(p.exists())
        self.assertEqual(self.git('show', ':a.c'), b'int x = 1;\n')

    def test_spaces_tabs_and_newlines_in_paths(self):
        name = 'space dir/a\tline\nb.c'
        self.stage(name)
        result = self.run_tool()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.git('show', ':' + name), b'int x = 1;\n')

    def test_excluded_files_need_no_formatter(self):
        for name in ('vendor/a.c', 'src/robot/vendor/a.h', 'src/a_generated.c', 'notes.txt'):
            self.stage(name, b'FAIL\n')
        self.env['CLANG_FORMAT'] = '/nonexistent/formatter'
        self.assertEqual(self.run_tool().returncode, 0)

    def test_staged_symlink_does_not_modify_target(self):
        target = self.stage('target.txt', b'FAIL\n')
        (self.root / 'a.c').symlink_to('target.txt')
        self.git('add', 'a.c')
        self.assertEqual(self.run_tool().returncode, 0)
        self.assertEqual(target.read_bytes(), b'FAIL\n')
        self.assertTrue((self.root / 'a.c').is_symlink())

    def test_version_mismatch_rejected_by_hook_and_make_targets(self):
        self.stage('src/robot/a.c')
        self.env['STUB_VERSION'] = '22.1.0'
        for action in ('hook', 'format', 'format-check'):
            with self.subTest(action=action):
                self.assert_failure_preserves(action)

    def test_missing_formatter_preserves_files(self):
        self.stage('a.c')
        self.env['CLANG_FORMAT'] = '/nonexistent/formatter'
        self.assert_failure_preserves()

    def test_make_format_and_check_use_same_formatter(self):
        p = self.stage('src/robot/a.c')
        self.assertNotEqual(self.run_tool('format-check').returncode, 0)
        self.assertEqual(self.run_tool('format').returncode, 0)
        self.assertEqual(p.read_bytes(), b'int x = 1;\n')
        self.assertEqual(self.run_tool('format-check').returncode, 0)
        self.assertEqual(self.git('show', ':src/robot/a.c'), b'int x=1;\n')

    def test_make_format_failure_preserves_files(self):
        self.stage('a.c')
        self.stage('z.c', b'FAIL\n')
        self.assert_failure_preserves('format')


if __name__ == '__main__':
    unittest.main()
