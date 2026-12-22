"""Run generated firmware checks against synthetic SHA-256 inventories only."""
import copy
import importlib.util
import json
from pathlib import Path
import shlex
import subprocess
import unittest
import tempfile
import hashlib

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('zigma_installer', ROOT/'computer/installer.py')
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)
CATALOG = json.loads((ROOT/'computer/known-firmware.json').read_text())
BASE = 'ciccio-original-kernel20'
OVERLAY = 'ciccia-original-kernel23'
APP = '/root/app_server/wifi_app_server_grit'
NAV = '/root/hoslam/demo_rplidar'

class FirmwareChecks(unittest.TestCase):
    def run_checks(self, name=BASE, pair=None, changed=None, requested='full', catalog=None):
        variant = CATALOG['variants'][name]
        hashes = dict(variant['files'])
        if pair:
            hashes.update(next(p['files'] for p in CATALOG['variants'][BASE]['native_pairs']
                               if p['name'] == pair))
        for path, value in (changed or {}).items():
            if value is None:
                hashes.pop(path, None)
            else:
                hashes[path] = value
        fake = ['sha256sum() {', ' case "$1" in']
        for path, value in hashes.items():
            fake.append(' ' + shlex.quote(path) + ') printf "%s  %s\\n" ' + shlex.quote(value) + ' "$1";;')
        fake += [' *) return 1;;', ' esac', '}']
        script = 'set -eu\n' + '\n'.join(fake) + '\n'
        script += 'layout=' + shlex.quote(variant['layout']) + '\n'
        script += 'profile=' + shlex.quote(requested) + '\nrequested_profile=$profile\n'
        script += installer.firmware_checks(CATALOG if catalog is None else catalog)
        script += '\nprintf "RESULT:%s:%s:%s:%s\\n" "$profile" "$firmware_bad" "${firmware_wifi_bin:-}" "${firmware_wifi_libs:-}"\n'
        subprocess.run(['sh', '-n'], input=script, text=True, check=True, capture_output=True)
        result = subprocess.run(['sh'], input=script, text=True, check=True, capture_output=True)
        outcome = next(line for line in result.stdout.splitlines() if line.startswith('RESULT:'))
        return outcome, result.stdout + result.stderr

    def test_uart_exact_profile(self):
        base = 'spark980-fw4556-overlay20'
        component = next(p for p in CATALOG['variants'][base]['component_profiles']
                         if p['name'] == 'zigma-uart-20261212')
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(base, changed=component['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn('Firmware recognized: zigma-uart-20261212', output)
        for path in component['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a' * 64)):
                changed = dict(component['files'])
                changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))
        for path in (APP, NAV):
            changed = dict(component['files'])
            changed[path] = CATALOG['variants'][base]['files'][path]
            self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_issue40_exact_profile(self):
        base = 'direct-kernel16'
        cp = next(p for p in CATALOG['variants'][base]['component_profiles']
                  if p['name'] == 'abir-x8-argentina-puron-kernel16')
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(base, changed=cp['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/usr/bin:/usr/lib:/lib')
            self.assertIn('Firmware recognized: ' + cp['name'], output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                changed = dict(cp['files']); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))
        # A different readable vendor client is advisory even on this component profile.
        changed = dict(cp['files'])
        changed['/root/yg/ygclient'] = CATALOG['variants'][base]['files']['/root/yg/ygclient']
        self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:full:0:'))

    def test_issue20_full_and_strict_components(self):
        # Hash differences reported in diagnostic-20261201-204110-144463.json.
        observed = {
            '/root/yg/ygclient': '2bc882825a5d8d56286f5f792add41a842593d292ee059317ff2d3fbc8c95d2e',
            '/root/etc/init.d/S70yg': 'd700033a380b880f8a68a0d67f80ae012cfdec0733f43ff4f0305bb67bf04a35',
        }
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(changed=observed, requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn('Firmware recognized: zigma-spark-980-issue20-kernel20', output)
        for path in CATALOG['variants'][BASE]['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                changed = dict(observed); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(changed=changed)[0].startswith('RESULT:ssh:1:'))
        changed = dict(observed)
        changed.update(CATALOG['variants'][BASE]['native_pairs'][0]['files'])
        self.assertTrue(self.run_checks(changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_issue20_preserves_existing_decisions(self):
        old = copy.deepcopy(CATALOG)
        variant = old['variants'][BASE]
        variant['component_profiles'] = [p for p in variant['component_profiles']
                                        if p['name'] != 'zigma-spark-980-issue20-kernel20']
        variant.pop('component_selector_files')
        for base, variant in old['variants'].items():
            cases = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            cases += [p['files'] for p in variant.get('component_profiles', [])]
            for case in cases:
                for mutation in ({}, {APP: 'a'*64}, {NAV: None},
                                 {'/root/etc/init.d/S70yg': 'a'*64}):
                    changed = dict(case); changed.update(mutation)
                    with self.subTest(base=base, mutation=mutation):
                        self.assertEqual(self.run_checks(base, changed=changed, catalog=old)[0],
                                         self.run_checks(base, changed=changed)[0])

    def test_xstyle_issue16_strict_components(self):
        name = "robojet-x-style-issue16-kernel23"
        component = next(p for p in CATALOG['variants'][OVERLAY]['component_profiles'] if p['name'] == name)
        result, output = self.run_checks(name=OVERLAY, changed=component['files'])
        self.assertEqual(result, "RESULT:full:0:/root/bin:/root/lib:/lib:/usr/lib")
        self.assertIn("Firmware recognized: " + name, output)
        for path in component['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, "a"*64)):
                with self.subTest(path=path, value=value):
                    hashes = dict(component['files']); hashes[path] = value
                    result, _ = self.run_checks(name=OVERLAY, changed=hashes)
                    self.assertTrue(result.startswith("RESULT:ssh:1:"))

    def test_xstyle_ciccia_strict_components(self):
        name = 'robojet-x-style-issue16-kernel23'
        component = next(p for p in CATALOG['variants'][OVERLAY]['component_profiles'] if p['name'] == name)
        hashes = dict(component['files'])
        hashes['/root/etc/init.d/S51hoslam'] = component['navigation_startup_alternative_sha256']
        result, output = self.run_checks(name=OVERLAY, changed=hashes)
        self.assertEqual(result, 'RESULT:full:0:/root/bin:/root/lib:/lib:/usr/lib')
        self.assertIn('exact reviewed hardware adaptation', output)
        for path in hashes:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                with self.subTest(path=path, value=value):
                    bad = dict(hashes); bad[path] = value
                    result, _ = self.run_checks(name=OVERLAY, changed=bad)
                    self.assertTrue(result.startswith('RESULT:ssh:1:'))
        invalid = copy.deepcopy(CATALOG)
        cp = next(p for p in invalid['variants'][OVERLAY]['component_profiles'] if p['name'] == name)
        cp['navigation_startup_alternative_sha256'] = 'bad'
        with self.assertRaises(ValueError): installer.firmware_checks(invalid)

    def test_issue15_reconstructed_navigation_identity(self):
        repaired = "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6"
        damaged = "7c9cbd01f1f115252ac5af002e7e17c8fcff745a3d43fe20a7dbc124f6672bc7"
        for name in ('okami-u100-plus-issue15-kernel11', 'ciccia-okami-issue15-kernel23'):
            with self.subTest(name=name):
                self.assertEqual(CATALOG['variants'][name]['files'][NAV], repaired)
                result, _ = self.run_checks(name=name, changed={NAV: repaired})
                self.assertEqual(result, 'RESULT:full:0:/usr/bin:/usr/lib:/lib')
                result, _ = self.run_checks(name=name, changed={NAV: damaged})
                self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_okami_issue15_strict_base(self):
        name = 'okami-u100-plus-issue15-kernel11'
        result, output = self.run_checks(name=name)
        self.assertEqual(result, 'RESULT:full:0:/usr/bin:/usr/lib:/lib')
        self.assertIn('Firmware recognized: ' + name, output)
        for path in (APP, NAV, '/dev/mtd2', '/dev/mtd3'):
            with self.subTest(path=path):
                result, _ = self.run_checks(name=name, changed={path: None if path == '/root/yg/ygclient' else 'a'*64})
                self.assertTrue(result.startswith('RESULT:ssh:1:'))
        catalog = copy.deepcopy(CATALOG)
        catalog['variants'][name]['strict'] = 'yes'
        with self.assertRaises(ValueError):
            installer.firmware_checks(catalog)

    def test_ciccia_issue15_strict_candidate(self):
        name = 'ciccia-okami-issue15-kernel23'
        result, output = self.run_checks(name=name)
        self.assertEqual(result, 'RESULT:full:0:/usr/bin:/usr/lib:/lib')
        self.assertIn('Firmware recognized: ' + name, output)
        for path in CATALOG['variants'][name]['files']:
            with self.subTest(path=path):
                result, _ = self.run_checks(name=name, changed={path: None if path == '/root/yg/ygclient' else 'a'*64})
                self.assertTrue(result.startswith('RESULT:ssh:1:'))
        for path in ('/dev/mtd1', '/dev/mtd2', '/root/modules/8189fs.ko'):
            old = CATALOG['variants']['okami-u100-plus-issue15-kernel11']['files'][path]
            result, _ = self.run_checks(name=name, changed={path: old})
            self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_abir_profile_strict_components(self):
        cp = next(p for p in CATALOG['variants'][BASE]['component_profiles']
                  if p['name'] == 'abir-x8-issue12-kernel20')
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(changed=cp['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn('Firmware recognized: abir-x8-issue12-kernel20', output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                changed = dict(cp['files']); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_abir_extension_preserves_existing_profiles(self):
        old = copy.deepcopy(CATALOG)
        old['variants'][BASE].pop('component_profiles')
        for base, variant in old['variants'].items():
            cases = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            cases += [p['files'] for p in variant.get('component_profiles', [])]
            for case in cases:
                for mutation in ({}, {APP: 'a'*64}, {NAV: None}):
                    changed = dict(case); changed.update(mutation)
                    with self.subTest(base=base, mutation=mutation):
                        self.assertEqual(self.run_checks(base, changed=changed, catalog=old)[0],
                                         self.run_checks(base, changed=changed)[0])

    def test_issue10_full_and_strict_components(self):
        base = 'direct-kernel16'
        cp = CATALOG['variants'][base]['component_profiles'][0]
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(base, changed=cp['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/usr/bin:/usr/lib:/lib')
            self.assertIn('Firmware recognized: ciccio-issue10-kernel16', output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                changed = dict(cp['files']); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))
        # This complete Puron combination matches the reviewed Issue40 profile;
        # its different readable ygclient no longer prevents recognition.
        changed = dict(cp['files'])
        changed.update(CATALOG['variants'][BASE]['native_pairs'][0]['files'])
        result, output = self.run_checks(base, changed=changed)
        self.assertTrue(result.startswith('RESULT:full:0:'))
        self.assertIn('Firmware recognized: abir-x8-argentina-puron-kernel16', output)
        changed[APP] = 'a' * 64
        self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_issue10_extension_preserves_other_decisions(self):
        old = copy.deepcopy(CATALOG)
        old['variants']['direct-kernel16']['component_profiles'] = [
            p for p in old['variants']['direct-kernel16']['component_profiles']
            if p['name'] != 'ciccio-issue10-kernel16']
        old['variants']['direct-kernel16'].pop('component_selector_files')
        for base, variant in old['variants'].items():
            cases = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            cases += [p['files'] for p in variant.get('component_profiles', [])]
            for case in cases:
                for mutation in ({}, {APP: 'a'*64}, {NAV: None},
                                 {'/root/etc/init.d/S70yg': 'a'*64}):
                    changed = dict(case); changed.update(mutation)
                    for requested in ('ssh', 'tools', 'full'):
                        with self.subTest(base=base, mutation=mutation, requested=requested):
                            self.assertEqual(
                                self.run_checks(base, changed=changed, requested=requested, catalog=old)[0],
                                self.run_checks(base, changed=changed, requested=requested)[0])
        # Do not extend the exception to other bases where it was not accepted.
        script = CATALOG['variants']['direct-kernel16']['component_profiles'][0]['files']['/root/etc/init.d/S70yg']
        for base in old['variants']:
            if base != 'direct-kernel16':
                changed = {'/root/etc/init.d/S70yg': script}
                self.assertEqual(self.run_checks(base, changed=changed, catalog=old)[0],
                                 self.run_checks(base, changed=changed)[0])

    def test_issue10_ciccia_exact_components(self):
        base = 'ciccia-hybrid-01b-kernel23'
        cp = next(p for p in CATALOG['variants'][base]['component_profiles']
                  if p['name'] == 'ciccia-issue10-kernel23')
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(base, changed=cp['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/usr/bin:/usr/lib:/lib')
            self.assertIn('Firmware recognized: ciccia-issue10-kernel23', output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                changed = dict(cp['files']); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))
        changed = dict(cp['files'])
        changed['/root/modules/8189fs.ko'] = CATALOG['variants']['direct-kernel16']['files']['/root/modules/8189fs.ko']
        self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_issue10_ciccia_preserves_existing_profiles(self):
        old = copy.deepcopy(CATALOG)
        variant = old['variants']['ciccia-hybrid-01b-kernel23']
        variant['component_profiles'] = [p for p in variant['component_profiles']
                                         if p['name'] != 'ciccia-issue10-kernel23']
        variant.pop('component_selector_files')
        for base, variant in old['variants'].items():
            cases = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            cases += [p['files'] for p in variant.get('component_profiles', [])]
            for case in cases:
                for mutation in ({}, {APP: 'a'*64}, {NAV: None},
                                 {'/root/etc/init.d/S70yg': 'a'*64}):
                    changed = dict(case); changed.update(mutation)
                    with self.subTest(base=base, mutation=mutation):
                        self.assertEqual(self.run_checks(base, changed=changed, catalog=old)[0],
                                         self.run_checks(base, changed=changed)[0])

    def test_issue10_selector_validation(self):
        for value in ('bad', ['/tmp/unreviewed'], [APP],
                      ['/root/etc/init.d/S70yg']*2, [None]):
            catalog = copy.deepcopy(CATALOG)
            catalog['variants']['direct-kernel16']['component_selector_files'] = value
            with self.subTest(value=value), self.assertRaises(ValueError):
                installer.firmware_checks(catalog)
        catalog = copy.deepcopy(CATALOG)
        variant = catalog['variants']['direct-kernel16']
        variant['component_profiles'][0]['files']['/root/etc/init.d/S70yg'] = variant['files']['/root/etc/init.d/S70yg']
        with self.assertRaises(ValueError):
            installer.firmware_checks(catalog)

    def test_robojet_original_exact_components(self):
        base = 'direct-kernel16'
        cp = next(p for p in CATALOG['variants'][base]['component_profiles']
                  if p['name'] == 'robojet-issue08-kernel16')
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(base, changed=cp['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/usr/bin:/usr/lib:/lib')
            self.assertIn('Firmware recognized: robojet-issue08-kernel16', output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                changed = dict(cp['files']); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))
        adapted = CATALOG['variants']['ciccia-hybrid-01b-kernel23']['component_profiles'][0]['files']
        for path in ('/root/modules/8189fs.ko', '/root/etc/init.d/S51hoslam', APP, NAV):
            changed = dict(cp['files'])
            changed[path] = adapted[path] if path not in (APP, NAV) else CATALOG['variants'][base]['files'][path]
            with self.subTest(mixed_component=path):
                self.assertTrue(self.run_checks(base, changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_robojet_original_preserves_existing_profiles(self):
        old = copy.deepcopy(CATALOG)
        old['variants']['direct-kernel16']['component_profiles'] = [
            p for p in old['variants']['direct-kernel16']['component_profiles']
            if p['name'] != 'robojet-issue08-kernel16']
        for base, variant in old['variants'].items():
            cases = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            cases += [p['files'] for p in variant.get('component_profiles', [])]
            for case in cases:
                for mutation in ({}, {APP: 'a'*64}, {NAV: None}):
                    changed = dict(case); changed.update(mutation)
                    with self.subTest(base=base, mutation=mutation):
                        self.assertEqual(self.run_checks(base, changed=changed, catalog=old)[0],
                                         self.run_checks(base, changed=changed)[0])

    def test_robojet_ciccia_exact_component_profile(self):
        base='ciccia-hybrid-01b-kernel23'
        component=CATALOG['variants'][base]['component_profiles'][0]
        files=component['files']
        result,output=self.run_checks(base,changed=files)
        self.assertEqual(result,'RESULT:full:0:/usr/bin:/usr/lib:/lib')
        self.assertIn('ciccia-robojet-issue08-kernel23',output)
        for path in files:
            with self.subTest(path=path):
                changed=dict(files);changed[path]=None if path == '/root/yg/ygclient' else 'a'*64
                self.assertTrue(self.run_checks(base,changed=changed)[0].startswith('RESULT:ssh:1:'))
        for path in (APP,NAV):
            changed=dict(files);changed[path]=CATALOG['variants'][base]['files'][path]
            self.assertTrue(self.run_checks(base,changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_okami_overlay_profile_and_unknown_components(self):
        component = next(p for p in CATALOG['variants'][OVERLAY]['component_profiles']
                         if p['name'] == 'okami-u100-plus-issue09-kernel23')
        files = component['files']
        result, output = self.run_checks(OVERLAY, changed=files)
        self.assertEqual(result, 'RESULT:full:0:/root/bin:/root/lib:/lib:/usr/lib')
        self.assertIn(component['name'], output)
        for path in files:
            for bad in ((None,) if path == '/root/yg/ygclient' else (None, 'a'*64)):
                with self.subTest(path=path, bad=bad):
                    changed = dict(files); changed[path] = bad
                    self.assertTrue(self.run_checks(OVERLAY, changed=changed)[0].startswith('RESULT:ssh:1:'))
        changed = dict(files); changed[NAV] = CATALOG['variants'][OVERLAY]['files'][NAV]
        self.assertTrue(self.run_checks(OVERLAY, changed=changed)[0].startswith('RESULT:ssh:1:'))

    def test_original_bases_unchanged(self):
        for name in CATALOG['variants']:
            with self.subTest(name=name):
                result, _ = self.run_checks(name)
                self.assertTrue(result.startswith('RESULT:full:0:'))
        self.assertIn(':/usr/bin:/usr/lib:/lib', self.run_checks('direct-kernel16')[0])

    def test_issue01b_hybrid_exact_components(self):
        name = 'ciccia-hybrid-01b-kernel23'
        original = CATALOG['variants']['direct-kernel16']
        hybrid = CATALOG['variants'][name]
        self.assertEqual({p for p in original['files']
                          if original['files'][p] != hybrid['files'][p]},
                         {'/dev/mtd1', '/dev/mtd2', '/root/modules/8189fs.ko'})
        self.assertEqual(hybrid['layout'], 'direct')
        for requested in ['ssh', 'tools', 'full']:
            result, output = self.run_checks(name, requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/usr/bin:/usr/lib:/lib')
            self.assertIn('Firmware recognized: ' + name, output)
        for path in hybrid['files']:
            if path == '/root/yg/ygclient':
                continue  # Existing readable-client warning policy is unchanged.
            with self.subTest(path=path):
                result, _ = self.run_checks(name, changed={path:'a'*64})
                self.assertTrue(result.startswith('RESULT:ssh:1:'))
        result, _ = self.run_checks(name, pair='puron')
        self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_issue03_hybrid_exact_components(self):
        name = 'ciccia-hybrid-03-kernel23'
        hybrid = CATALOG['variants'][name]
        self.assertEqual(hybrid['layout'], 'direct')
        self.assertEqual(hybrid['files']['/dev/mtd3'], CATALOG['variants'][BASE]['files']['/dev/mtd3'])
        self.assertEqual(hybrid['files']['/dev/mtd2'], CATALOG['variants'][OVERLAY]['files']['/dev/mtd2'])
        self.assertEqual(hybrid['files'][NAV], CATALOG['variants'][BASE]['native_pairs'][0]['files'][NAV])
        self.assertTrue(self.run_checks(name)[0].startswith('RESULT:full:0:/root/bin:'))
        for path in hybrid['files']:
            if path == '/root/yg/ygclient':
                continue
            with self.subTest(path=path):
                self.assertTrue(self.run_checks(name, changed={path: 'a'*64})[0].startswith('RESULT:ssh:1:'))

    def test_puron_pair_all_requested_profiles(self):
        for requested in ['ssh', 'tools', 'full']:
            with self.subTest(profile=requested):
                result, output = self.run_checks(pair='puron', requested=requested)
                self.assertTrue(result.startswith('RESULT:' + requested + ':0:'))
                self.assertIn('Native firmware: puron\n', output)
                self.assertIn('Puron saved maps and live LiDAR are supported', output)

    def test_puron_app_with_original_navigation(self):
        result, output = self.run_checks(pair='puron-app-original-navigation')
        self.assertTrue(result.startswith('RESULT:full:0:'))
        self.assertIn('Native firmware: puron-app-original-navigation', output)

    def test_other_bases_do_not_inherit_puron_pair(self):
        for name in ['direct-kernel16']:
            result, _ = self.run_checks(name, pair='puron')
            self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_issue01a_overlay_full(self):
        variant = CATALOG['variants'][OVERLAY]
        self.assertEqual(variant['layout'], 'overlay')
        self.assertEqual(variant['files']['/dev/mtd2'],
                         '0e912343ba5e0ce27e302c3b98b0755540be6c503838d6bf8cca0633d2300d3c')
        self.assertEqual(variant['files']['/dev/mtd3'],
                         '84f570dfc1bcdf115e7e009025861a5c2b0a72be6d6315b28a1828e50fcc065f')
        self.assertEqual(variant['native_pairs'][0]['files'], {
            APP:'784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912',
            NAV:'6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8'})
        for requested in ['ssh', 'tools', 'full']:
            with self.subTest(profile=requested):
                result, output = self.run_checks(OVERLAY, pair='puron', requested=requested)
                self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
                self.assertIn('Native firmware: puron', output)
                self.assertIn('Firmware recognized: ciccia-original-kernel23', output)

    def test_overlay_uncatalogued_mixed_pair(self):
        result, _ = self.run_checks(OVERLAY, pair='puron-app-original-navigation')
        self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_bad_or_unreadable_native_files(self):
        for name in [BASE, OVERLAY]:
            for path in [APP, NAV]:
                for value in ['a'*64, None]:
                    with self.subTest(base=name, path=path, value=value):
                        result, output = self.run_checks(name, pair='puron', changed={path:value})
                        self.assertTrue(result.startswith('RESULT:ssh:1:'))
                        self.assertIn('Native firmware UNKNOWN', output)

    def test_no_independent_hash_allowlists(self):
        puron = next(p['files'] for p in CATALOG['variants'][BASE]['native_pairs'] if p['name']=='puron')
        result, _ = self.run_checks(changed={NAV:puron[NAV]})
        self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_required_components_still_checked(self):
        for name in [BASE, OVERLAY]:
            for path in CATALOG['variants'][name]['files']:
                if path in [APP, NAV, '/root/yg/ygclient']:
                    continue
                with self.subTest(base=name, path=path):
                    result, _ = self.run_checks(name, pair='puron', changed={path:'a'*64})
                    self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_ygclient_advisory_for_every_base_and_component_profile(self):
        path = '/root/yg/ygclient'
        for name, variant in CATALOG['variants'].items():
            cases = [('base', {})]
            cases += [(p['name'], p['files']) for p in variant.get('component_profiles', [])]
            for label, files in cases:
                for value in ('6f9a7e1aa2ef30e7c277bdc4ae47ff9f7e04546dbd1c1210afe5cc224aef26cd',
                              'a' * 64, None, 'invalid'):
                    with self.subTest(base=name, component=label, value=value):
                        changed = dict(files)
                        changed[path] = value
                        result, output = self.run_checks(name, changed=changed)
                        if value is None or value == 'invalid':
                            self.assertTrue(result.startswith('RESULT:ssh:1:'))
                        else:
                            self.assertTrue(result.startswith('RESULT:full:0:'))
                            expected = files.get(path, variant['files'][path])
                            if value != expected:
                                self.assertIn('Firmware WARNING: ' + path, output)

    def test_ygclient_warning_policy_unchanged(self):
        result, output = self.run_checks(pair='puron', changed={'/root/yg/ygclient':'a'*64})
        self.assertTrue(result.startswith('RESULT:full:0:'))
        self.assertIn('Firmware WARNING: /root/yg/ygclient', output)
        result, _ = self.run_checks(pair='puron', changed={'/root/yg/ygclient':None})
        self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_native_pair_validation(self):
        for mode in ['bad-hash', 'bad-path', 'duplicate-pair', 'duplicate-name', 'bad-name', 'bad-note']:
            catalog = copy.deepcopy(CATALOG)
            pairs = catalog['variants'][BASE]['native_pairs']
            if mode == 'bad-hash': pairs[0]['files'][APP] = 'a;echo injected'
            if mode == 'bad-path': pairs[0]['files']['/tmp/other'] = pairs[0]['files'].pop(APP)
            if mode == 'duplicate-pair': pairs.append(copy.deepcopy(pairs[0]))
            if mode == 'duplicate-name': pairs[1]['name'] = pairs[0]['name']
            if mode == 'bad-name': pairs[0]['name'] = 'puron;false'
            if mode == 'bad-note': pairs[0]['note'] = 'one\ntwo'
            with self.subTest(mode=mode), self.assertRaises(ValueError):
                installer.firmware_checks(catalog)

    def test_issue04_full_component_profile(self):
        cp = CATALOG['variants'][OVERLAY]['component_profiles'][0]
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(OVERLAY, changed=cp['files'], requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn('Firmware recognized: ciccia-issue04-original-navigation', output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else ('a'*64, None)):
                altered = dict(cp['files']); altered[path] = value
                with self.subTest(path=path, value=value):
                    result, _ = self.run_checks(OVERLAY, changed=altered)
                    self.assertTrue(result.startswith('RESULT:ssh:1:'), result)

    def test_issue04_not_a_cross_base_or_navigation_allowlist(self):
        cp = CATALOG['variants'][OVERLAY]['component_profiles'][0]
        pair = {p: cp['files'][p] for p in (APP, NAV)}
        for base in CATALOG['variants']:
            if base == OVERLAY:
                continue
            result, _ = self.run_checks(base, changed=pair)
            self.assertTrue(result.startswith('RESULT:ssh:1:'))
        for nav in ('1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664',
                    CATALOG['variants'][BASE]['native_pairs'][0]['files'][NAV]):
            altered = dict(cp['files']); altered[NAV] = nav
            self.assertTrue(self.run_checks(OVERLAY, changed=altered)[0].startswith('RESULT:ssh:1:'))
        # An Issue04 app pair on otherwise original Ciccia must not bypass its
        # distinct daemon and startup checks.
        self.assertTrue(self.run_checks(OVERLAY, changed=pair)[0].startswith('RESULT:ssh:1:'))

    def test_russian_original_exact_components(self):
        cp = CATALOG['variants'][OVERLAY]['component_profiles'][1]
        original = dict(cp['files']); original['/root/modules/8189fs.ko'] = None
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(OVERLAY, changed=original, requested=requested)
            self.assertTrue(result.startswith('RESULT:' + requested + ':0:'))
            self.assertIn('Firmware recognized: issue04-russian-original', output)
        for path in cp['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'b'*64)):
                changed = dict(original); changed[path] = value
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(OVERLAY, changed=changed)[0].startswith('RESULT:ssh:1:'))
        # Native pair alone cannot authorize a foreign base or Ciccia Wi-Fi.
        for base, variant in CATALOG['variants'].items():
            if (variant['files'][APP], variant['files'][NAV]) == (cp['files'][APP], cp['files'][NAV]):
                continue  # a base that natively ships this exact pair is not foreign
            self.assertTrue(self.run_checks(base, changed={APP:cp['files'][APP], NAV:cp['files'][NAV]})[0].startswith('RESULT:ssh:1:'))

    def test_component_module_replacements_are_narrow(self):
        for mode in ('non-module', 'missing-new', 'kept-old', 'not-a-dict'):
            c = copy.deepcopy(CATALOG); cp = c['variants'][OVERLAY]['component_profiles'][1]
            if mode == 'non-module': cp['replace_module_checks'] = {'/root/app_server/daemon':'/root/firmware/arobot/modules/8723ds.ko'}
            if mode == 'missing-new': cp['files'].pop('/root/firmware/arobot/modules/8723ds.ko')
            if mode == 'kept-old': cp['files']['/root/modules/8189fs.ko'] = 'a'*64
            if mode == 'not-a-dict': cp['replace_module_checks'] = []
            with self.subTest(mode=mode), self.assertRaises(ValueError): installer.firmware_checks(c)

    def test_navigation_calibration_digest_only_ignores_numeric_exports(self):
        script = installer.firmware_checks(CATALOG)
        helper = script[script.index('firmware_calibration_digest() {'):script.index('verify_firmware_files() {')]
        with tempfile.TemporaryDirectory() as d:
            path = Path(d)/'S51hoslam'
            def digest(text):
                path.write_text(text)
                return subprocess.check_output(['sh', '-c', helper+'\nfirmware_calibration_digest "$1"', 'test', str(path)], text=True)
            template = '#!/bin/sh\n\texport HOSLAM_LASER_ANGLE=CALIBRATION\nexport HOSLAM_LIDAR_MODEL=camsense\n'
            expected = hashlib.sha256(template.encode()).hexdigest()
            for value in ('-2.870378', '+1.25', '0', '43.000000'):
                self.assertEqual(digest(template.replace('CALIBRATION', value)), expected)
            for value in ('1; reboot', '$(id)', '1 # comment', 'nan', ''):
                self.assertNotEqual(digest(template.replace('CALIBRATION', value)), expected)
            self.assertNotEqual(digest(template.replace('CALIBRATION', '1').replace('camsense', 'other')), expected)

    def test_legacy_decisions_identical_without_issue04_extension(self):
        legacy = copy.deepcopy(CATALOG)
        for variant in legacy['variants'].values():
            variant.pop('component_profiles', None)
        for name, variant in legacy['variants'].items():
            pairs = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            for pair in pairs:
                for requested in ('ssh', 'tools', 'full'):
                    for mutation in ({}, {APP:'a'*64}, {NAV:None}, {'/root/bin/hold380':'b'*64}):
                        changed = dict(pair); changed.update(mutation)
                        with self.subTest(name=name, pair=pair, requested=requested, mutation=mutation):
                            old = self.run_checks(name, changed=changed, requested=requested, catalog=legacy)[0]
                            new = self.run_checks(name, changed=changed, requested=requested)[0]
                            self.assertEqual(old, new)

    def test_component_profile_validation(self):
        for mode in ('missing-file', 'wrong-base', 'bad-path', 'bad-name', 'bad-hash', 'duplicate', 'overlap-native'):
            c = copy.deepcopy(CATALOG)
            ps = c['variants'][OVERLAY]['component_profiles']; p = ps[0]
            if mode == 'missing-file': p['files'].pop('/root/app_server/daemon')
            if mode == 'wrong-base': p['files']['/dev/mtd2'] = 'a'*64
            if mode == 'bad-path': p['files']['/tmp/a;false'] = 'a'*64
            if mode == 'bad-name': p['name'] = 'bad;false'
            if mode == 'bad-hash': p['files'][APP] = 'bad'
            if mode == 'duplicate': ps.append(copy.deepcopy(p))
            if mode == 'overlap-native': p['files'][APP] = c['variants'][OVERLAY]['files'][APP]
            with self.subTest(mode=mode), self.assertRaises(ValueError):
                installer.firmware_checks(c)

    def test_fw4556_overlay20_exact_base(self):
        name = 'spark980-fw4556-overlay20'
        variant = CATALOG['variants'][name]
        self.assertEqual(variant['layout'], 'overlay')
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(name, requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn('Firmware recognized: ' + name, output)
        for path in variant['files']:
            # The base profile tolerates an unknown ygclient hash with a warning.
            values = (None,) if path == '/root/yg/ygclient' else (None, 'b'*64)
            for value in values:
                with self.subTest(path=path, value=value):
                    self.assertTrue(self.run_checks(name, changed={path: value})[0].startswith('RESULT:ssh:1:'))
        # Same app/navigation pair on the original Ciccia overlay base keeps its own decision.
        ciccia = CATALOG['variants'][OVERLAY]
        self.assertNotEqual(ciccia['files']['/dev/mtd3'], variant['files']['/dev/mtd3'])
        mixed = {path: value for path, value in variant['files'].items() if not path.startswith('/dev/')}
        self.assertTrue(self.run_checks(OVERLAY, changed=mixed)[0].startswith('RESULT:ssh:1:'))

    def test_issue34_exact_base_and_strict_components(self):
        name = 'spark980-fw4558-issue34-overlay20'
        variant = CATALOG['variants'][name]
        self.assertEqual(variant['layout'], 'overlay')
        self.assertTrue(variant['strict'])
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(name, requested=requested)
            self.assertEqual(result, 'RESULT:' + requested + ':0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn('Firmware recognized: ' + name, output)
        for path in variant['files']:
            for value in ((None,) if path == "/root/yg/ygclient" else (None, 'a'*64)):
                with self.subTest(path=path, value=value):
                    result, _ = self.run_checks(name, changed={path: value})
                    self.assertTrue(result.startswith('RESULT:ssh:1:'))
        previous = CATALOG['variants']['spark980-fw4556-overlay20']['files']
        for path in ('/dev/mtd1', '/dev/mtd2', '/dev/mtd3', '/root/app_server/daemon'):
            with self.subTest(mixed_previous_component=path):
                self.assertTrue(self.run_checks(name, changed={path: previous[path]})[0].startswith('RESULT:ssh:1:'))

    def test_redmond_issue50_full_profile_and_ygclient_policy(self):
        name = 'redmond-r670s-ywls-167-overlay'
        variant = CATALOG['variants'][name]
        self.assertFalse(variant['strict'])
        self.assertEqual(len(variant['files']), 24)
        for requested in ('ssh', 'tools', 'full'):
            result, output = self.run_checks(name, requested=requested)
            self.assertEqual(result, f'RESULT:{requested}:0:/root/bin:/root/lib:/lib:/usr/lib')
            self.assertIn(f'Firmware recognized: {name}', output)
        result, output = self.run_checks(name, changed={'/root/yg/ygclient': 'a' * 64})
        self.assertEqual(result, 'RESULT:full:0:/root/bin:/root/lib:/lib:/usr/lib')
        self.assertIn('Firmware WARNING: /root/yg/ygclient has unknown SHA-256', output)
        self.assertTrue(self.run_checks(name, changed={'/root/yg/ygclient': None})[0].startswith('RESULT:ssh:1:'))
        for path in ('/root/bin/wpa_cli', '/root/bin/hostapd',
                     '/root/etc/init.d/S60wifi', '/root/etc/init.d/S61network', APP, NAV):
            with self.subTest(path=path):
                result, _ = self.run_checks(name, changed={path: 'a' * 64})
                self.assertTrue(result.startswith('RESULT:ssh:1:'))

    def test_issue34_preserves_existing_decisions(self):
        old = copy.deepcopy(CATALOG)
        old['variants'].pop('spark980-fw4558-issue34-overlay20')
        for name, variant in old['variants'].items():
            cases = [{}] + [p['files'] for p in variant.get('native_pairs', [])]
            cases += [p['files'] for p in variant.get('component_profiles', [])]
            for case in cases:
                for mutation in ({}, {APP: 'a'*64}, {NAV: None}):
                    changed = dict(case); changed.update(mutation)
                    with self.subTest(name=name, mutation=mutation):
                        self.assertEqual(self.run_checks(name, changed=changed, catalog=old)[0],
                                         self.run_checks(name, changed=changed)[0])

    def test_issue34_calibration_template_scoped_to_base(self):
        name = 'spark980-fw4558-issue34-overlay20'
        template = CATALOG['variants'][name]['navigation_calibration_template_sha256']
        self.assertEqual(template, CATALOG['variants']['spark980-fw4556-overlay20']['navigation_calibration_template_sha256'])
        script = installer.firmware_checks(CATALOG)
        start = script.index(' firmware_variant=' + name)
        branch = script[start:script.index('\n ;;', start)]
        self.assertIn('firmware_calibration_template=' + template, branch)
        self.assertTrue(branch.rstrip().endswith('firmware_calibration_template='))

    def test_base_navigation_calibration_template(self):
        name = 'spark980-fw4556-overlay20'
        template = CATALOG['variants'][name]['navigation_calibration_template_sha256']
        script = installer.firmware_checks(CATALOG)
        start = script.index(' firmware_variant=' + name)
        branch = script[start:script.index('\n ;;', start)]
        self.assertIn('firmware_calibration_template=' + template, branch)
        self.assertTrue(branch.rstrip().endswith('firmware_calibration_template='))
        for mode in ('bad-hash', 'no-nav-init', 'not-a-string'):
            c = copy.deepcopy(CATALOG); v = c['variants'][name]
            if mode == 'bad-hash': v['navigation_calibration_template_sha256'] = 'abc'
            if mode == 'no-nav-init': v['files'].pop('/root/etc/init.d/S51hoslam')
            if mode == 'not-a-string': v['navigation_calibration_template_sha256'] = ['a'*64]
            with self.subTest(mode=mode), self.assertRaises(ValueError):
                installer.firmware_checks(c)

if __name__ == '__main__':
    unittest.main()
