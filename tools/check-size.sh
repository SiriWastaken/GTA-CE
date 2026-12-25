#!/bin/sh
# Fails if the program image is over budget. The linker only checks BSS, and
# convbin silently splits a program that is too big.
# usage: check-size.sh file.obj image_limit
size=$(cedev-config --prefix)/binutils/bin/z80-none-elf-size
"$size" -A "$1" | awk -v limit="$2" '
    /^\.bss/ { bss = $2; next }
    /^\./    { image += $2 }
    END {
        if (!image) { print "FAIL no sections found"; exit 1 }
        printf "image %d of %d bytes, bss %d of 60690 bytes\n", image, limit, bss
        if (image > limit) { print "FAIL program image is over budget"; exit 1 }
    }'
