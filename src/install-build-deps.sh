#!/bin/sh
# Build dependencies for Debian and Ubuntu.
# Pass --dev to also install optional development tools (clang-format).
set -eu
if ! command -v apt-get >/dev/null 2>&1; then
    printf '%s\n' 'This script requires apt-get. See src/README.md for the tool list.' >&2
    exit 1
fi
if [ "$(id -u)" -ne 0 ]; then
    exec sudo sh "$0" "$@"
fi
packages='build-essential python3 curl ca-certificates file xz-utils bzip2'
for arg in "$@"; do
    case "$arg" in
        --dev) packages="$packages clang-format" ;;
        *) printf 'Unknown option: %s\n' "$arg" >&2; exit 2 ;;
    esac
done
apt-get update
# shellcheck disable=SC2086
apt-get install $packages
