#!/bin/sh
set -eu
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
COMPUTER_DIR="$SCRIPT_DIR/../computer"
cd "$COMPUTER_DIR"
if ! command -v python3 >/dev/null 2>&1 || ! python3 -c 'import sys; assert sys.version_info >= (3,10)'; then
    echo 'Python 3.10+ is required.' >&2
    exit 1
fi
if [ ! -x .wizard-venv/bin/python ]; then python3 -m venv .wizard-venv; fi
if ! .wizard-venv/bin/python -c 'import paramiko, cryptography, serial' 2>/dev/null; then
    .wizard-venv/bin/python -m pip install -r requirements-wizard.txt
fi
exec .wizard-venv/bin/python uart_step01.py "$@"
