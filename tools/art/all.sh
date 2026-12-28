#!/bin/sh
# Paints every picture, and makes the palettes and the masks.
set -e
cd "$(dirname "$0")/../.."
python3 tools/art/headers.py
python3 tools/art/ground.py
python3 tools/art/sprites.py & a=$!
python3 tools/art/screens.py
wait $a
tools/masks.py palette play art/panel/digits.png
tools/masks.py palette sprites art/bat/normal.png
tools/masks.py palette title art/title/logo_top.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
