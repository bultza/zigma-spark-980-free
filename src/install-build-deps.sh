#!/bin/sh
# Build dependencies for Debian and Ubuntu.
# Pass --dev to also install optional development tools (clang-format).
set -eu
if ! command -v apt-get >/dev/null 2>&1; then
    printf '%s\n' 'This script requires apt-get. See src/README.md for the tool list.' >&2
    exit 1
fi
apt() {
    if [ "$(id -u)" -eq 0 ]; then apt-get "$@"; else sudo apt-get "$@"; fi
}
dev=0
packages='build-essential python3 curl ca-certificates file xz-utils bzip2'
for arg in "$@"; do
    case "$arg" in
        --dev) packages="$packages python3-venv"; dev=1 ;;
        *) printf 'Unknown option: %s\n' "$arg" >&2; exit 2 ;;
    esac
done
apt update
# shellcheck disable=SC2086
apt install $packages
if [ "$dev" -eq 1 ]; then
    sh "$(dirname "$0")/install-clang-format.sh"
fi
