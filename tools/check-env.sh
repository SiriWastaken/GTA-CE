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

if command -v python3 >/dev/null; then
    echo "ok   python3"
else
    echo "FAIL python3 is missing, the city map is made with it"
    exit 1
fi

bin=$(cedev-config --prefix)/bin
status=0
for tool in ez80-clang ez80-link convimg convbin; do
    if [ -x "$bin/$tool" ]; then
        echo "ok   $tool"
    else
        echo "FAIL $tool is missing from $bin"
        status=1
    fi
done
exit $status
