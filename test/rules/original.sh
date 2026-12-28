#!/bin/sh
# original.sh LIST LOG: one run of the original in MAME's 48K Spectrum.
# PINESY is the emulator, ARKANOID_ROMS the folder of its ROM sets.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
: "${ARKANOID_ROMS:?the folder that has the spectrum ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
ARKANOID_LIST=$1 ARKANOID_LOG=$2 ARKANOID_TAP="$here/../../original/Arkanoid.tap" SDL_VIDEODRIVER=dummy \
timeout -k 5 "${ARKANOID_TIME:-100}" "$PINESY" -- spectrum -rompath "$ARKANOID_ROMS" -video none -sound none -nothrottle \
 -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "$w" > "$w/out" 2>&1
tail -3 "$w/out" | grep -v '^Average'; rm -r "$w"
