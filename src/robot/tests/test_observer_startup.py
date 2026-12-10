import json,os,subprocess,tempfile,time,unittest
from pathlib import Path
D=Path(os.environ.get('OBSERVER_TEST_DIR', str(Path(__file__).resolve().parents[1]/'build/tests')))
class T(unittest.TestCase):
 def test_new_identity_precedes_slow_initialization_and_keeps_watchdog(self):
  for prior in ('missing','old_generation'):
   with self.subTest(prior=prior),tempfile.TemporaryDirectory() as td:
    p=Path(td);fifo=p/'slow-log';os.mkfifo(fifo);status=p/'status.json'
    if prior=='old_generation':status.write_text(json.dumps({'observer_pid':999999,'observer_start_ticks':1,'observer_monotonic_ms':time.monotonic()*1000,'working_status':'AutoClean'}))
    proc=subprocess.Popen([str(D/'observer-fixed-host'),str(p),str(fifo)],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    def health():return subprocess.run([str(D/'core-host'),'--check-health',str(status),'--check-exe',str(D/'observer-fixed-host')],capture_output=True).returncode
    try:
     end=time.monotonic()+2;data=None
     while time.monotonic()<end:
      if status.exists():
       data=json.loads(status.read_text())
       if data.get('observer_pid')==proc.pid:break
      time.sleep(.01)
     self.assertEqual(data['observer_pid'],proc.pid);self.assertEqual(data['observer_state'],'initializing');self.assertEqual(data['working_status'],'unknown');self.assertEqual(data['observed_at'],0);self.assertEqual(health(),0)
     stale={**data,'observer_monotonic_ms':time.monotonic()*1000-21000};status.write_text(json.dumps(stale));self.assertNotEqual(health(),0)
     bad={**data,'observer_start_ticks':data['observer_start_ticks']+1};status.write_text(json.dumps(bad));self.assertNotEqual(health(),0)
     status.write_text(json.dumps(data));self.assertEqual(health(),0)
     # Release blocked first read. Normal publication replaces initialization.
     f=os.open(fifo,os.O_WRONLY|os.O_NONBLOCK);os.close(f)
     end=time.monotonic()+2
     while time.monotonic()<end:
      data=json.loads(status.read_text())
      if data.get('observer_state')=='observing':break
      time.sleep(.01)
     self.assertEqual(data['observer_state'],'observing');self.assertEqual(health(),0)
    finally:
     proc.terminate()
     try:proc.wait(timeout=.2)
     except subprocess.TimeoutExpired:proc.kill();proc.wait()
     proc.stderr.close()
 def test_failed_initial_publication_exits(self):
  with tempfile.TemporaryDirectory() as td:
   p=subprocess.run([str(D/'observer-fixed-host'),td+'/missing',td+'/log'],capture_output=True,timeout=2)
   self.assertEqual(p.returncode,1);self.assertIn(b'initial status write',p.stderr)
if __name__=='__main__':unittest.main(verbosity=2)
