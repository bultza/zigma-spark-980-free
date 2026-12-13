#!/bin/sh
set -eu
exec "$(dirname -- "$0")/install-from-linux-step02-ssh.sh" "$@"
