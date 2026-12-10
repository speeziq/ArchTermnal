#!/usr/bin/env bash
# MIT License
#
# Copyright (c) Speeziq
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

set -euo pipefail

project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
prefix="${PREFIX:-/usr/local}"
make_arguments=(-C "$project_root" install "PREFIX=$prefix")

if [[ -n "${DESTDIR:-}" ]]; then
    make_arguments+=("DESTDIR=$DESTDIR")
fi

make -C "$project_root" build

if [[ -n "${DESTDIR:-}" || "$prefix" == "$HOME" || "$prefix" == "$HOME/"* || "$EUID" -eq 0 ]]; then
    make "${make_arguments[@]}"
elif command -v sudo >/dev/null 2>&1; then
    sudo make "${make_arguments[@]}"
else
    printf 'System installation needs root. Set PREFIX="$HOME/.local" for a user install.\n' >&2
    exit 1
fi
