#!/bin/sh
# cover.sh MISSION [CASES [PASSES]]: the comparison, then the lines of the rules
# that it did not reach. It needs Apple's or LLVM's coverage tools.
root=$(cd "$(dirname "$0")/../.." && pwd); m=$1; side=1; [ "$m" -gt 2 ] && side=2
mkdir -p "$root/build/cov"
[ -f "$root/build/map/side$side-TBIRDS$m" ] || python3 "$root/tools/map/disk.py" > /dev/null
cd "$root/build/cov" && rm -f ./*.profraw
cc -DHOST -O2 -w -std=gnu99 -fprofile-instr-generate -fcoverage-mapping -o compare "$root"/test/rules/compare.c "$root"/test/rules/z80.c $(ls "$root"/src/rules/*.c | grep -v bank.c) || exit 1
for s in 1 2 3 4; do LLVM_PROFILE_FILE=$s.profraw ./compare "$m" "../map/side$side-TBIRDS$m" "${2:-60}" "${3:-300}" $s > $s.txt & done; wait
grep -h -B8 '^case' [1-4].txt | head -${LINES_MAX:-50}; grep -h '^mission\|lost' [1-4].txt
xcrun llvm-profdata merge -o all.profdata ./*.profraw
xcrun llvm-cov show ./compare -instr-profile=all.profdata "$root/src/rules/m$m.c" "$root/src/rules/who.c" | grep -E '^ +[0-9]+\| +0\|' | grep -v '#define\||}$\|| *}$' | cut -c1-100
