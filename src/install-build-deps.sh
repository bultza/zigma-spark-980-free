#!/bin/sh
# Build dependencies for Debian and Ubuntu.
# Pass --dev to also install optional development tools: clang-format at the
# version pinned in .clang-format-version, installed with pipx for the invoking
# user (distribution packages cannot pin an exact clang-format version).
set -eu
if ! command -v apt-get >/dev/null 2>&1; then
    printf '%s\n' 'This script requires apt-get. See src/README.md for the tool list.' >&2
    exit 1
fi
if [ "$(id -u)" -ne 0 ]; then
    exec sudo sh "$0" "$@"
fi
packages='build-essential python3 curl ca-certificates file xz-utils bzip2'
dev=0
for arg in "$@"; do
    case "$arg" in
        --dev) dev=1 packages="$packages pipx" ;;
        *) printf 'Unknown option: %s\n' "$arg" >&2; exit 2 ;;
    esac
done
apt-get update
# shellcheck disable=SC2086
apt-get install $packages
if [ "$dev" -eq 1 ]; then
    version=$(cat "$(dirname "$0")/../.clang-format-version")
    # Install for the user who ran sudo, not for root.
    if [ -n "${SUDO_USER:-}" ] && [ "$SUDO_USER" != root ]; then
        sudo -u "$SUDO_USER" -H pipx install --force "clang-format==$version"
    else
        pipx install --force "clang-format==$version"
    fi
fi
