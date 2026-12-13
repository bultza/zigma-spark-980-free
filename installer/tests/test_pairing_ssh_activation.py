"""The pairing SSH handover must verify the new address before acceptance."""

import json
from pathlib import Path
import sys
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'computer'))
import wizard


class PairingHandover(unittest.TestCase):
    def test_trial_starts_on_ap_and_accepts_on_home(self):
        calls = []

        class Robot:
            def __init__(self, host, key, directory):
                self.host, self.key, self.directory = host, key, directory
                self.host_key = None

            def command(self, value, timeout=15, **_):
                calls.append((self.host, value))
                if value == 'cat /proc/sys/kernel/random/boot_id':
                    return 'boot-id'
                if value == '/root/zigma-free/activate status':
                    return ('Trial pending; test' if not any(x[1] == '/root/zigma-free/activate accept'
                                                          for x in calls) else 'Local mode accepted; test')
                if value == 'cat /root/zigma-free/data/access.token':
                    return 'fixture-token'
                return ''

        class Response:
            status = 200
            def __enter__(self):
                return self
            def __exit__(self, *_):
                return False
            def read(self, _):
                return json.dumps({'state': 'fixture'}).encode()

        class Opener:
            def open(self, request, timeout=4):
                self.test.assertEqual(request.full_url, 'http://192.0.2.2:8765/api/status')
                self.test.assertEqual(request.get_header('Authorization'), 'Bearer fixture-token')
                return Response()

        opener = Opener()
        opener.test = self
        ap = Robot('192.0.2.1', object(), Path('/tmp'))
        ap.host_key = object()

        def home_ip():
            self.assertIn(('192.0.2.1', '/root/zigma-free/activate start'), calls)
            return '192.0.2.2'

        with mock.patch.object(wizard, 'Robot', Robot), \
             mock.patch.object(wizard.urllib.request, 'build_opener', return_value=opener), \
             mock.patch.object(wizard, 'wait_until', side_effect=lambda fn, *_a, **_k: fn()), \
             mock.patch.object(wizard, 'open_robot_web'):
            url = wizard.activate(ap, allow_manual_reboot=False, verify_host=home_ip)

        self.assertEqual(url, 'http://192.0.2.2:8765')
        self.assertIn(('192.0.2.2', '/root/zigma-free/activate accept'), calls)
        self.assertNotIn(('192.0.2.1', '/root/zigma-free/activate accept'), calls)


if __name__ == '__main__':
    unittest.main()
