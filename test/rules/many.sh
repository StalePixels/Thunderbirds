#!/bin/sh
# many.sh MISSION [CASES [PASSES]]: the comparison in 4 parts at the same time.
root=$(cd "$(dirname "$0")/../.." && pwd); m=$1
side=1; [ "$m" -gt 2 ] && side=2
file=$root/build/map/side$side-TBIRDS$m
[ -f "$file" ] || python3 "$root/tools/map/disk.py" > /dev/null
for s in 1 2 3 4; do "$root/build/test/compare" "$m" "$file" "${2:-100}" "${3:-400}" $s > "$root/build/test/compare$m-$s.txt" 2>&1 & done
wait
grep -h -B12 '^case' "$root"/build/test/compare$m-?.txt | head -${LINES_MAX:-60}
grep -h '^mission\|lost' "$root"/build/test/compare$m-?.txt
