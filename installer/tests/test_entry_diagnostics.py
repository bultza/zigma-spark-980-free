"""Read-only unknown-script diagnostics and the SSH-only init policy."""
import copy
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('diagnostic_installer', ROOT/'computer/installer.py')
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)
TEMPLATE = (ROOT/'robot/install.sh.in').read_text()
CATALOG = json.loads((ROOT/'computer/known-firmware.json').read_text())
COMMON_INIT = '1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4'
ISSUE15_INIT = '60d49ff4c71e5935df11959e1bd12e172ff5db055b08bbf17848158325350a59'
REDMOND_INIT = 'cdf56310f4d290d2527d2f6e0ff26a2eb0f4819762c39210e1d4b386375d8375'
DISPATCHER = 'dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4'


class EntryDiagnostics(unittest.TestCase):
    def diagnose(self, path, documented=False, script=True, unreadable=False, busybox=False):
        baseline = hashlib.sha256(path.read_bytes()).hexdigest() if documented else 'f'*64
        catalog = {'variants': {}, 'diagnostic_script_hashes': {'/etc/inittab': [baseline]}}
        hashes, _ = installer.diagnostic_scripts(catalog)
        # Redirect only the fixture's logical baseline path, never real /etc files.
        hashes = hashes.replace('/etc/inittab:', str(path)+':')
        block = TEMPLATE.split('# Content baselines are informational and separate from firmware identity.\n', 1)[1]
        block = block.split('echo SYSTEM_DIAGNOSTICS_BEGIN', 1)[0]
        block = block.replace('@@DIAGNOSTIC_SCRIPT_HASHES@@', hashes)
        sha = 'sha() { sha256sum "$1" | cut -d " " -f 1; }'
        if unreadable:
            sha = 'sha() { return 1; }'
        source = 'set -eu\n'+sha+'\n'
        if busybox:
            source += 'od() { busybox od "$@"; }\nwc() { busybox wc "$@"; }\n'
        source += block
        source += '\ndiagnostic_file '+shlex.quote(str(path))+(' script' if script else '')
        source += '\necho DIAGNOSTIC_COMPLETED\n'
        result = subprocess.run(['sh'], input=source, text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('DIAGNOSTIC_COMPLETED', result.stdout)
        return result.stdout

    def test_unknown_text_is_reported_without_execution(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'startup'; marker = Path(directory)/'executed'
            text = '#!/bin/sh\ntouch '+shlex.quote(str(marker))+'\necho ejecución\n'
            path.write_text(text, encoding='utf-8')
            output = self.diagnose(path)
            self.assertIn('SCRIPT_CONTENT_BEGIN '+str(path), output)
            self.assertIn(text, output)
            self.assertIn('SCRIPT_CONTENT_END '+str(path), output)
            self.assertFalse(marker.exists())
            self.assertEqual(path.read_text(encoding='utf-8'), text)

    @unittest.skipUnless(shutil.which('busybox'), 'BusyBox is not installed')
    def test_busybox_byte_and_size_tools(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'startup'; path.write_text('#!/bin/sh\necho busybox-text\n')
            output = self.diagnose(path, busybox=True)
            self.assertIn('SCRIPT_CONTENT_BEGIN', output)
            self.assertIn('echo busybox-text', output)
            path.write_bytes(b'\x7fELF\x00busybox-binary')
            output = self.diagnose(path, busybox=True)
            self.assertNotIn('SCRIPT_CONTENT_BEGIN', output)
            self.assertNotIn('busybox-binary', output)

    def test_documented_text_is_not_resent(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'startup'; path.write_text('DOCUMENTED_SCRIPT_BODY\n')
            output = self.diagnose(path, documented=True)
            self.assertIn('documented SHA256', output)
            self.assertNotIn('DOCUMENTED_SCRIPT_BODY', output)
            self.assertNotIn('SCRIPT_CONTENT_BEGIN', output)

    def test_binaries_are_never_printed_even_under_a_script_path(self):
        for data in (b'\x7fELF\x00BINARY_SECRET', b'#!/bin/sh\n\x00BINARY_SECRET'):
            with self.subTest(data=data), tempfile.TemporaryDirectory() as directory:
                path = Path(directory)/'startup'; path.write_bytes(data)
                output = self.diagnose(path)
                self.assertIn('not readable text', output)
                self.assertNotIn('BINARY_SECRET', output)
                self.assertNotIn('SCRIPT_CONTENT_BEGIN', output)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'dropbear'; path.write_bytes(b'PRINTABLE_BINARY_BODY')
            output = self.diagnose(path, script=False)
            self.assertNotIn('PRINTABLE_BINARY_BODY', output)
            self.assertNotIn('SCRIPT_CONTENT_BEGIN', output)

    def test_missing_symlink_directory_and_hash_failure_are_advisory(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'startup'; path.write_text('PRIVATE_TARGET\n')
            link = Path(directory)/'link'; link.symlink_to(path)
            for candidate, status in ((link, 'symlink'), (Path(directory)/'missing', 'MISSING'),
                                      (Path(directory), 'not-regular')):
                with self.subTest(status=status):
                    output = self.diagnose(candidate)
                    self.assertIn(status, output)
                    self.assertNotIn('PRIVATE_TARGET', output)
            output = self.diagnose(path, unreadable=True)
            self.assertIn('SHA256=UNREADABLE', output)
            self.assertNotIn('PRIVATE_TARGET', output)

    def test_size_bound_and_empty_script(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'startup'; path.write_bytes(b'x'*65537)
            output = self.diagnose(path)
            self.assertIn('exceeds 65536 bytes', output)
            self.assertNotIn('SCRIPT_CONTENT_BEGIN', output)
            path.write_bytes(b'')
            output = self.diagnose(path)
            self.assertIn('SCRIPT_CONTENT_BEGIN', output)
            self.assertIn('bytes=0', output)

    def test_baselines_are_per_path_and_diagnostic_only(self):
        hashes, paths = installer.diagnostic_scripts()
        source = hashes+'\n'
        source += 'diagnostic_script_known /etc/inittab '+COMMON_INIT+'\n'
        source += 'if diagnostic_script_known /etc/init.d/rcS '+COMMON_INIT+'; then exit 90; fi\n'
        source += 'if diagnostic_script_known /etc/inittab '+REDMOND_INIT+'; then exit 91; fi\n'
        subprocess.run(['sh'], input='set -eu\n'+source, text=True, check=True, capture_output=True)
        self.assertIn('/etc/init.d/rcS', shlex.split(paths))
        self.assertNotIn('/usr/sbin/dropbear', shlex.split(paths))
        for variant in CATALOG['variants'].values():
            for digest in variant.get('s70yg_alternatives_sha256', []):
                self.assertIn('/root/etc/init.d/S70yg:'+digest, hashes)
        # Informational startup hashes are the hashes published in the variant sheets.
        for doc in (ROOT.parent/'robot-variants').glob('*.md'):
            for path, digest in re.findall(
                    r'\|\s*(/root/etc/init\.d/(?:S50app|S51hoslam|S60wifi))\s*\|\s*`([a-f0-9]{64})`\s*\|',
                    doc.read_text(encoding='utf-8')):
                self.assertIn(digest, CATALOG['diagnostic_script_hashes'][path])
        changed = copy.deepcopy(CATALOG)
        changed['diagnostic_script_hashes'] = {'/root/etc/init.d/S50app': ['a'*64]}
        self.assertEqual(installer.firmware_checks(CATALOG), installer.firmware_checks(changed))
        changed['diagnostic_script_hashes'] = {'/root/yg/etc/wpa_supplicant.conf': ['a'*64]}
        with self.assertRaises(ValueError):
            installer.diagnostic_scripts(changed)

    def preflight(self, profile, inittab=REDMOND_INIT, dispatcher=DISPATCHER, dropbear=True):
        block = TEMPLATE.split('test -x /usr/sbin/dropbear', 1)[1]
        block = 'test -x /usr/sbin/dropbear'+block.split('if test "$(sha /usr/sbin/dropbear)', 1)[0]
        source = '''set -eu
test() {
 if [ "$1" = -x ] && [ "$2" = /usr/sbin/dropbear ];then return DROPBEAR_STATUS;fi
 command test "$@"
}
sha() {
 case "$1" in
 /etc/init.d/S70user) echo DISPATCHER_HASH;;
 /etc/inittab) echo INITTAB_HASH;;
 *) return 1;;
 esac
}
fail() { echo "ERROR: $*" >&2;exit 1; }
profile=PROFILE
'''
        source = source.replace('DROPBEAR_STATUS', '0' if dropbear else '1')
        source = source.replace('DISPATCHER_HASH', dispatcher).replace('INITTAB_HASH', inittab)
        source = source.replace('profile=PROFILE', 'profile='+shlex.quote(profile))
        return subprocess.run(['sh'], input=source+block+'\necho PREFLIGHT_PASSED\n',
                              text=True, capture_output=True)

    def test_redmond_inittab_allows_only_ssh(self):
        for profile in ('ssh', 'tools', 'full'):
            with self.subTest(profile=profile):
                result = self.preflight(profile)
                self.assertEqual(result.returncode, 0 if profile == 'ssh' else 1, result.stderr)
                self.assertEqual('PREFLIGHT_PASSED' in result.stdout, profile == 'ssh')
                self.assertEqual('SSH boot chain is unreviewed' in result.stderr, profile != 'ssh')

    def test_reviewed_init_variants_still_pass_all_profiles(self):
        for digest in (COMMON_INIT, ISSUE15_INIT):
            for profile in ('ssh', 'tools', 'full'):
                with self.subTest(digest=digest, profile=profile):
                    result = self.preflight(profile, inittab=digest)
                    self.assertEqual(result.returncode, 0, result.stderr)

    def test_ssh_still_requires_dispatcher_and_executable_dropbear(self):
        result = self.preflight('ssh', dispatcher='f'*64)
        self.assertEqual(result.returncode, 1)
        self.assertIn('SSH persistence dispatcher is unreviewed', result.stderr)
        result = self.preflight('ssh', dropbear=False)
        self.assertEqual(result.returncode, 1)
        self.assertIn('No executable Dropbear', result.stderr)

    def test_generated_scripts_resolve_diagnostics_for_each_profile(self):
        for profile in ('ssh', 'tools', 'full'):
            with self.subTest(profile=profile), patch.object(installer, 'files_for', return_value={}):
                script, _, _ = installer.build(profile, 'ecdsa-sha2-nistp256 fixture',
                                               'http://127.0.0.1:8000')
                self.assertNotIn(b'@@', script)
                subprocess.run(['sh', '-n'], input=script, check=True, capture_output=True)


if __name__ == '__main__':
    unittest.main()
