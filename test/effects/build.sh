#!/bin/sh
# build.sh ROM: compares the effects of all missions with the original's. ROM is
# the 16K of 48K BASIC. src/late/effects.c writes to a window of the Next's
# memory, which is an array here.
cd "$(dirname "$0")/../.." && mkdir -p build/test build/test/stub/arch || exit 1
printf '#define ZXN_WRITE_MMU0(x) ((void)0)\n#define ZXN_WRITE_MMU1(x) ((void)0)\n' > build/test/stub/arch/zxn.h
{ echo '#include <stdint.h>'; echo '#include "../../test/rules/z80.h"'; echo 'extern uint8_t out_samples[0x4000];'
  sed -e 's|\*(uint8_t \*)(0x2000 . (at & 0x1FFF)) = v;|out_samples[at] = v;|' -e 's|return \*(const uint8_t \*)a;|return z.m[a];|' src/late/effects.c; } > build/test/effects_host.c
cc -O2 -w -Ibuild/test/stub -Isrc '-D__preserves_regs(...)=' -D__z88dk_callee= -o build/test/effects test/effects/compare.c build/test/effects_host.c test/rules/z80.c || exit 1
[ -f build/map/side2-TBIRDS4 ] || python3 tools/map/disk.py > /dev/null
for m in 1 2 3 4; do side=1; [ $m -gt 2 ] && side=2; build/test/effects $m build/map/side$side-TBIRDS$m "$1" || bad=1; done
exit ${bad:-0}
