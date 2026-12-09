#!/usr/bin/env bash
set -euo pipefail

PREFIX="${PREFIX:-/usr/local}"
make clean && make

if [ -w "$PREFIX/bin" ] || [ "$(id -u)" -eq 0 ]; then
    install -d "$PREFIX/bin"
    install -m 0755 build/cjangd "$PREFIX/bin/cjangd"
    echo "Installed to $PREFIX/bin/cjangd"
else
    mkdir -p "$HOME/.local/bin"
    install -m 0755 build/cjangd "$HOME/.local/bin/cjangd"
    echo "Installed to $HOME/.local/bin/cjangd"
fi
