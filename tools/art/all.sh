#!/bin/sh
# all.sh: paints all pictures, then makes the palettes and the masks from them.
cd "$(dirname "$0")/../.." && python3 tools/art/paint.py || exit 1
for m in 1 2 3 4; do
    python3 tools/masks.py palette room$m art/tiles$m/set0-0.png &&
    python3 tools/masks.py palette people$m art/bodies$m/00.png &&
    python3 tools/masks.py palette panel$m art/panel$m/all.png || exit 1
done
python3 tools/masks.py palette title art/title/second.png
python3 tools/masks.py palette loading art/loading/screen.png
python3 tools/masks.py make | tail -3 && python3 tools/masks.py check | tail -1
