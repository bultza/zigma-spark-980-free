#!/usr/bin/env python3
"""Prepare two FTP-ready PHP files locally; never connects to a server."""
import argparse
import base64
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
FIELDS = ('Certificate_Pem', 'Private_Key', 'End_Point', 'Region_Info')


def prepare(response_file, output):
    data = json.loads(response_file.read_text(encoding='utf-8'))
    if not isinstance(data, dict) or any(not isinstance(data.get(k), str) or not data[k] for k in FIELDS):
        raise ValueError('Response requires four nonempty string fields: ' + ', '.join(FIELDS))
    encoded = base64.b64encode(json.dumps({k: data[k] for k in FIELDS}).encode()).decode('ascii')
    template = (HERE/'installer.php').read_text()
    assert template.count('__ZIGMA_RESPONSE_BASE64__') == 1
    output.mkdir(mode=0o700, parents=True, exist_ok=False)
    (output/'installer.php').write_text(template.replace('__ZIGMA_RESPONSE_BASE64__', encoded), encoding='utf-8')
    (output/'installer.php').chmod(0o600)
    (output/'health.php').write_bytes((HERE/'health.php').read_bytes())
    print('Prepared installer.php and health.php for FTP. Contains authorized cloud credentials; keep out of Git.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--response', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    prepare(args.response, args.output)
