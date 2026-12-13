"""Run the installer's default initialization against an isolated filesystem."""
import json
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
ZIGMA={'ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc','4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a','8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c'}
class Defaults(unittest.TestCase):
 def exercise(self, firmware_hash, existing=None):
  source=(ROOT/'robot/install.sh.in').read_text().split('# BEGIN EXPERIMENTAL DEFAULTS',1)[1].split('# END EXPERIMENTAL DEFAULTS',1)[0]
  with tempfile.TemporaryDirectory() as folder:
   path=Path(folder)/'config.json'
   if existing is not None:path.write_text(existing)
   script='set -eu\nstage='+shlex.quote(folder)+'\n'
   script+='sha() { printf "%s\\n" '+shlex.quote(firmware_hash)+'; }\nreplace() { cp "$1" "$2"; chmod "$3" "$2"; }\n'
   script+=source.replace('/root/etc/zigma-experiments.json',str(path))
   subprocess.run(['sh'],input=script,text=True,check=True,capture_output=True)
   return path.read_text()
 def test_catalog_defaults(self):
  catalog=json.loads((ROOT/'computer/known-firmware.json').read_text())
  cases=[]
  for name,v in catalog['variants'].items():
   cases.append((name,v['files']['/root/app_server/wifi_app_server_grit']))
   for p in v.get('native_pairs',[])+v.get('component_profiles',[]):cases.append((p['name'],p['files']['/root/app_server/wifi_app_server_grit']))
  for name,hash_ in cases+[('unknown','0'*64)]:
   with self.subTest(profile=name):self.assertEqual(json.loads(self.exercise(hash_)),dict(auto_wakeup=hash_ in ZIGMA,manual_control=hash_ in ZIGMA))
 def test_saved_choices_preserved_exactly(self):
  for a in [True,False]:
   for m in [True,False]:
    saved=json.dumps(dict(auto_wakeup=a,manual_control=m),indent=2)+'\n'
    for hash_ in [next(iter(ZIGMA)),'0'*64]:self.assertEqual(self.exercise(hash_,saved),saved)
if __name__=='__main__':unittest.main()
