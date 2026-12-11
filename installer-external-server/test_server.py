#!/usr/bin/env python3
"""Local integration checks with synthetic credentials only."""
import argparse
import concurrent.futures
import json
import os
from pathlib import Path
import socket
import sqlite3
import subprocess
import tempfile
import time
import urllib.error
import urllib.request

HERE = Path(__file__).resolve().parent


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--php', default='php')
    args = p.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        private = Path(temp)/'private'
        private.mkdir(mode=0o700)
        credentials = dict(Certificate_Pem='TEST-CERT', Private_Key='TEST-KEY',
                           End_Point='cloud.invalid', Region_Info='test')
        config = private/'response.json'
        config.write_text(json.dumps(credentials)); config.chmod(0o600)
        with socket.socket() as sock:
            sock.bind(('127.0.0.1', 0)); port = sock.getsockname()[1]
        env = dict(os.environ, ZIGMA_REGISTER_DIR=str(private))
        with open(Path(temp)/'server.log', 'wb') as log:
            server = subprocess.Popen([args.php, '-S', f'127.0.0.1:{port}', '-t', str(HERE)],
                                      env=env, stdout=log, stderr=log)
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
            def request(path, body=None, method=None):
                req = urllib.request.Request(f'http://127.0.0.1:{port}/installer.php'+path,
                                             data=body, method=method)
                try:
                    response = opener.open(req, timeout=10)
                except urllib.error.HTTPError as error:
                    response = error
                with response:
                    return response.status, json.loads(response.read())
            try:
                for _ in range(50):
                    try:
                        status, health = request('/health'); break
                    except urllib.error.URLError:
                        time.sleep(.05)
                else:
                    raise AssertionError('PHP did not start')
                assert status == 200 and health['service'] == 'zigma-external-register', health
                expected = dict(credentials, Request_Result='success', Cert_Changed='true')
                session = '/register/'+'a'*32
                inputs = [None, b'', b'not json', b'[]', b'{}', b'x'*20000,
                          json.dumps({'Firmware_Version':'1.6.7','Thing_Type':'robot',
                                      'WiFi_Password':'DO-NOT-STORE', 'Identity_Id':'PRIVATE-ID'}).encode()]
                for body in inputs:
                    assert request(session, body) == (200, expected)
                assert request(session+'?unexpected=1', b'{}', 'PUT') == (200, expected)
                assert request('/register', b'invalid') == (200, expected)
                with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
                    results = list(pool.map(lambda n: request('/register/'+f'{n:032x}', b'{}'), range(4)))
                assert results == [(200, expected)]*4
                dbpath = private/'requests.sqlite'
                with sqlite3.connect(dbpath) as db:
                    assert db.execute('select count(*) from requests').fetchone()[0] == 13
                    assert db.execute('select count(distinct session_id) from requests').fetchone()[0] == 5
                    assert db.execute('select count(*) from requests where truncated=1').fetchone()[0] == 1
                    assert db.execute('select firmware_version from requests where thing_type="robot"').fetchone()[0] == '1.6.7'
                assert b'DO-NOT-STORE' not in dbpath.read_bytes() and b'PRIVATE-ID' not in dbpath.read_bytes()
                assert dbpath.stat().st_mode & 0o777 == 0o600
                assert request('/unknown')[0] == 404
                # Statistics failure must not change registration response.
                dbpath.rename(private/'saved.sqlite'); dbpath.mkdir()
                assert request(session, b'{}') == (200, expected)
                config.unlink()
                assert request('/health')[0] == 503
                assert request(session)[0] == 503
                print('PASS: health, fixed response, malformed/large bodies, methods, retries, concurrency, SQLite counts/privacy/mode, DB failure and missing configuration.')
            finally:
                server.terminate(); server.wait(timeout=5)


if __name__ == '__main__':
    main()
