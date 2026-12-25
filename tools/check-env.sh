#!/bin/sh
# Checks that this machine can build GTA-CE. Exits non-zero if it cannot.
want=v15.0

if ! command -v cedev-config >/dev/null; then
    echo "FAIL cedev-config is not on PATH. Try: export PATH=\"\$HOME/CEdev/bin:\$PATH\""
    exit 1
fi

have=$(cedev-config --version)
if [ "$have" != "$want" ]; then
    echo "FAIL toolchain is $have, this project is pinned to $want"
    exit 1
fi
echo "ok   toolchain $have"
