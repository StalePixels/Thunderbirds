#!/bin/sh
# run.sh NAME SECONDS [debug|release] < extra scenario lines
# Starts the game on the Next in Pinesy, from NextZXOS on a copy of the SD card,
# with both originals on the card. The extra lines are those of pinesy-harness
# (key, snap, layer2, dump). A probe in $TB_PROBE runs too. It prints the folder
# of the run. TB_NET=1 leaves the originals out: the game downloads them, at real
# speed. TB_NET=0 leaves them out with no network: the game must name them.
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
build=$root/build/${3:-release}; out=$root/build/test; mkdir -p "$out"
cp "$root/original/Thunderbirds - Side A.dsk" "$out/a.dsk"
cp "$root/original/Thunderbirds - Side B.dsk" "$out/b.dsk"
{
echo "put $build/Thunderbirds.nex /tb/Thunderbirds.nex"
[ "$TB_NET" ] || printf 'put %s /tb/a.dsk\nput %s /tb/b.dsk\n' "$out/a.dsk" "$out/b.dsk"
echo 'autostart .cd "/tb"'
[ "$TB_NET" ] || printf 'autostart MOVE "a.dsk" TO "Thunderbirds - Side A.dsk"\nautostart MOVE "b.dsk" TO "Thunderbirds - Side B.dsk"\n'
echo 'autostart .nexload Thunderbirds.nex'
[ "$TB_NET" = 1 ] || printf 'no-network\nmame -nothrottle\n'
[ "$TB_NET" = 0 ] && echo 'mame -rs232_esp ""'
echo "seconds $2"
echo "timeout ${TB_TIMEOUT:-60}"
cat
} > "$out/$1.scn"
TB_HERE=$here TB_MAP=$build/tmp/Thunderbirds.map PINESY_HARNESS_PROBE=$TB_PROBE PINESY_HARNESS_RUNS=$out \
python3 "$PINESY_HARNESS/run.py" "$out/$1.scn" > "$out/$1.out" 2>&1
echo "exit $?"
image=$(readlink "$out/$1/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$1/latest"
