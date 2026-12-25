#!/bin/sh
# Downloads CEmu's core and the CE libraries and builds the test emulator into
# tools/emu/build. Nothing from it goes into the game. CEmu is GPLv3.
set -e
cd "$(dirname "$0")"
mkdir -p build
cd build
[ -d cemu ] || git clone -q https://github.com/CE-Programming/CEmu.git cemu
git -C cemu checkout -q 5492449f1b9d3b3a200041b078b6daba932b0c98
if [ ! -d clibs ]; then
    curl -sSfL -o clibs.zip https://github.com/CE-Programming/libraries/releases/download/v15.0/clibs_separately_in_zip.zip
    unzip -qo clibs.zip
fi

# Let run.c answer calls into the ROM, which we do not have.
if ! grep -q rom_call cemu/core/cpu.c; then
    awk '{ if (/context.opcode = cpu_fetch_byte\(\);/ && !done) {
             print "            if (cpu.registers.PC < 0x40000 && !cpu.PREFIX && !cpu.SUFFIX) { extern void rom_call(void); rom_call(); }"
             done = 1 }
           print }' cemu/core/cpu.c > cpu.tmp
    mv cpu.tmp cemu/core/cpu.c
fi
make -s -C cemu/core CC=cc CFLAGS="-w -O3 -std=gnu11 -Iarm/samd21a/include -Iarm/CMSIS/Core/Include"
frameworks=
[ "$(uname)" = Darwin ] && frameworks="-framework IOKit -framework CoreFoundation"
cc -Wall -O2 -std=gnu11 -Icemu/core ../run.c cemu/core/libcemucore.a $frameworks -lm -o run
echo "built $(pwd)/run"
