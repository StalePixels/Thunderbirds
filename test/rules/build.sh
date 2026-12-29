#!/bin/sh
# build.sh: compiles the comparison for this computer, in build/test/
cd "$(dirname "$0")/../.." && mkdir -p build/test &&
cc -DHOST -O2 -Wall -Wextra -std=gnu99 -Wno-unused-parameter -o build/test/compare test/rules/compare.c test/rules/z80.c $(ls src/rules/*.c | grep -v bank.c)
