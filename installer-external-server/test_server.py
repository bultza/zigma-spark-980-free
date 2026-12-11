#!/usr/bin/env python3
"""FTP-only hosting checks, synthetic data and localhost only."""
import argparse
import json
from pathlib import Path
import socket
import subprocess
import tempfile
import time
import urllib.error
import urllib.request
from prepare_upload import prepare


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--php', default='php')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        temp = Path(temp)
        credentials = dict(Certificate_Pem='TEST-CERT', Private_Key='TEST-KEY',
                           End_Point='cloud.invalid', Region_Info='test')
        source = temp/'response.json'; source.write_text(json.dumps(credentials))
        root = temp/'public'; prepare(source, root)
        original = {p.name: p.read_bytes() for p in root.iterdir()}
        with socket.socket() as sock:
            sock.bind(('127.0.0.1', 0)); port = sock.getsockname()[1]
        with open(temp/'server.log', 'wb') as log:
            # -n: no php.ini and no SQLite or other optional modules.
            server = subprocess.Popen([args.php, '-n', '-S', f'127.0.0.1:{port}', '-t', str(root)], stdout=log, stderr=log)
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
            def request(path, body=None, method=None):
                req = urllib.request.Request(f'http://127.0.0.1:{port}/'+path, data=body, method=method)
                try:
                    response = opener.open(req, timeout=5)
                except urllib.error.HTTPError as error:
                    response = error
                with response:
                    return response.status, json.loads(response.read())
            try:
                for _ in range(50):
                    try:
                        status, health = request('health.php'); break
                    except urllib.error.URLError:
                        time.sleep(.05)
                else:
                    raise AssertionError('PHP did not start')
                assert status == 200 and health == dict(service='zigma-external-register', protocol=1, experimental=True)
                expected = dict(credentials, Request_Result='success', Cert_Changed='true')
                for body in (None, b'', b'not-json', b'[]', b'{}', b'x'*20000, b'{"password":"NOT-STORED"}'):
                    assert request('installer.php', body) == (200, expected)
                assert request('installer.php?unexpected=1', b'{}', 'PUT') == (200, expected)
                assert request('installer.php/register/'+'a'*32, b'{}') == (200, expected)
                assert request('installer.php/health') == (200, health)
                assert {p.name:p.read_bytes() for p in root.iterdir()} == original
                (root/'installer.php').write_bytes((Path(__file__).parent/'installer.php').read_bytes())
                assert request('installer.php')[0] == 503
                assert request('health.php')[0] == 503
                print('PASS: plain PHP health/registration, fixed responses, malformed/large bodies, methods, old URLs, no storage writes and unconfigured template rejection. No optional PHP modules.')
            finally:
                server.terminate(); server.wait(timeout=5)


if __name__ == '__main__':
    main()
