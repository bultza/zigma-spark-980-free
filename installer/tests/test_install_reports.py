"""Robot completion reports: exit preservation and private HTTP receipt."""
import importlib.util
from pathlib import Path
import http.client
import hashlib
import subprocess
import shutil
import shlex
import tempfile
import threading
import unittest
from http.server import ThreadingHTTPServer

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('report_installer', ROOT/'computer/installer.py')
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)
TOKEN = 'a' * 32

class Reports(unittest.TestCase):
    def test_report_endpoint_stays_at_server_root(self):
        script, _, _ = installer.build('ssh', 'ecdsa-sha2-nistp256 fixture',
                                       'http://127.0.0.1:8080/'+'f'*32)
        self.assertIn(b'report_server=http://127.0.0.1:8080\n', script)

    def test_completion_captures_success_failure_and_rollback(self):
        template = (ROOT/'robot/install.sh.in').read_text()
        prefix = template.split('profile=@@PROFILE@@', 1)[0]
        prefix = prefix.replace('@@REPORT_TOKEN@@', TOKEN).replace('@@REPORT_SERVER@@', 'http://127.0.0.1:8000')
        for code in (0, 1, 7):
            for delivery in (0, 1):
                with self.subTest(code=code, delivery=delivery):
                    # No robot files touched: execute the real outer wrapper around a fixture.
                    fixture = prefix.replace('report_log=$(mktemp', 'wget() { echo REPORT_ATTEMPT >&2; return '+str(delivery)+'; }\nreport_log=$(mktemp')
                    fixture += "trap 'echo rollback-output >&2' EXIT\necho stdout-output\necho stderr-output >&2\n"
                    fixture += "false" if code == 1 else "exit " + str(code)
                    fixture += '\n) >"$report_log" 2>&1\n'
                    # Remove retained fixture logs after verifying warning behavior.
                    fixture = fixture.replace('exit "$report_rc"', 'rm -f "$report_log"\n exit "$report_rc"')
                    result = subprocess.run(['sh'], input=fixture, text=True, capture_output=True)
                    self.assertEqual(result.returncode, code, result.stderr)
                    for text in ('stdout-output', 'stderr-output', 'rollback-output', 'ZIGMA_INSTALL_EXIT_CODE='+str(code)):
                        self.assertIn(text, result.stdout)
                    self.assertIn('REPORT_ATTEMPT', result.stderr)
                    self.assertEqual('Could not send' in result.stderr, delivery != 0)

    def test_http_report_validation_and_storage(self):
        with tempfile.TemporaryDirectory() as directory:
            script = ('report_token='+TOKEN+'\n').encode()
            handler = installer.handler_for({'/install.sh': script}, directory)
            with ThreadingHTTPServer(('127.0.0.1', 0), handler) as server:
                worker = threading.Thread(target=server.serve_forever, daemon=True); worker.start()
                def request(path, data, headers=None):
                    conn = http.client.HTTPConnection(*server.server_address, timeout=3)
                    conn.request('POST', path, data, headers or {})
                    response = conn.getresponse(); response.read(); conn.close()
                    return response.status
                def get(path):
                    conn = http.client.HTTPConnection(*server.server_address, timeout=3)
                    conn.request('GET', path)
                    response = conn.getresponse(); response.read(); conn.close()
                    return response.status
                try:
                    endpoint = '/install-report/'+TOKEN
                    self.assertEqual(request('/install-report/wrong', b'secret'), 404)
                    self.assertEqual(request(endpoint, b'', {'Content-Length':'2097153'}), 413)
                    self.assertEqual(request(endpoint, b'', {'Content-Length':'invalid'}), 400)
                    payload = b'failure\nZIGMA_INSTALL_EXIT_CODE=7\n'
                    self.assertEqual(request(endpoint, payload), 200)
                    self.assertEqual(get('/install-report/'+'b'*32+'/begin/1/'+'0'*64), 404)
                    self.assertEqual(get(endpoint+'/begin/2097153/'+'0'*64), 400)
                    self.assertEqual(get(endpoint+'/piece/0/61'), 409)
                    self.assertEqual(get(endpoint+'/begin/2/'+hashlib.sha256(b'ab').hexdigest()), 200)
                    self.assertEqual(get(endpoint+'/piece/0/6163'), 200)
                    self.assertEqual(get(endpoint+'/end'), 409)
                    binary = b'first\x00line\n' + bytes(range(256)) * 9
                    checksum = hashlib.sha256(binary).hexdigest()
                    self.assertEqual(get(endpoint+f'/begin/{len(binary)}/{checksum}'), 200)
                    self.assertEqual(get(endpoint+'/piece/1/61'), 400)
                    for index, offset in enumerate(range(0, len(binary), 1024)):
                        self.assertEqual(get(endpoint+f'/piece/{index}/'+binary[offset:offset+1024].hex()), 200)
                    self.assertEqual(get(endpoint+'/end'), 200)
                    logs = list(Path(directory).glob('robot-install-*.log'))
                    self.assertEqual(len(logs), 2)
                    self.assertEqual({path.read_bytes() for path in logs}, {payload, binary})
                    # Exercise the actual shell wrapper using GET-only wget.
                    template = (ROOT/'robot/install.sh.in').read_text()
                    wrapper = template.split('profile=@@PROFILE@@', 1)[0]
                    wrapper = wrapper.replace('@@REPORT_TOKEN@@', TOKEN).replace(
                        '@@REPORT_SERVER@@', 'http://127.0.0.1:'+str(server.server_port))
                    busybox = shutil.which('busybox')
                    if busybox:
                        wrapper = wrapper.replace('report_log=$(mktemp',
                            'wget() { case " $* " in *--post*|*" -t "*) return 90;; esac; '+shlex.quote(busybox)+' wget "$@"; }\nreport_log=$(mktemp')
                    wrapper += 'echo actual-wget-output\nexit 9\n) >"$report_log" 2>&1\n'
                    result = subprocess.run(['sh'], input=wrapper, text=True, capture_output=True, timeout=20)
                    self.assertEqual(result.returncode, 9, result.stderr)
                    self.assertNotIn('Could not send', result.stderr)
                    logs = list(Path(directory).glob('robot-install-*.log'))
                    self.assertEqual(len(logs), 3)
                    self.assertTrue(any(b'actual-wget-output' in path.read_bytes() for path in logs))
                    conn = http.client.HTTPConnection(*server.server_address, timeout=3)
                    conn.request('GET', '/'+logs[0].name)
                    response = conn.getresponse(); response.read(); conn.close()
                    self.assertEqual(response.status, 404)
                finally:
                    server.shutdown(); worker.join()

if __name__ == '__main__':
    unittest.main()
