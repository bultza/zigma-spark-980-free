#!/bin/sh
# Install the exact formatter into an isolated, repository-local environment.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
version=$(cat "$root/.clang-format-version")
environment="$root/src/robot/build/clang-format-venv"
python3 -m venv "$environment"
"$environment/bin/python" -m pip install "clang-format==$version"
"$environment/bin/clang-format" --version
