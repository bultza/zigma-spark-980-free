import json
from pathlib import Path
import subprocess
import unittest

HELPER = Path(__file__).resolve().parents[1] / 'build/tests/options-host'

class OptionsCLI(unittest.TestCase):
    def test_wire_contract(self):
        for key, native in [('y_mop', 'SetYMopMode'), ('dnd', 'UndisturbMode')]:
            for value in ['true', 'false']:
                output = subprocess.check_output([HELPER, '--dry-run', key, value], text=True)
                queue, payload = output.split(' ', 1)
                self.assertEqual(queue, '4')
                self.assertEqual(json.loads(payload), {
                    'ProtocolVersion': '1.0', native: value == 'true', 'cmd_origin': 'app'})
    def test_reject_values(self):
        for key in ['y_mop', 'dnd']:
            for value in ['1', '0', 'True', '', 'true,false', 'null']:
                self.assertEqual(subprocess.run([HELPER, '--dry-run', key, value]).returncode, 2)

if __name__ == '__main__':
    unittest.main()
