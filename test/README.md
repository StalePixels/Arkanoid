# Tests

They read the memory of the running program and compare it. Python needs Pillow, and the original must be in `original/`. These variables of the shell say where the rest is:

| Variable | What |
|---|---|
| `ARKANOID_HARNESS` | the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image in MAME |
| `ARKANOID_ROMS` | a folder with MAME's ROM set `spectrum` |
| `PINESY` | the emulator for the original, when it is not in its usual place |

Build first. `-r` tests the release build. Without it, the tests take the debug build.

| Test | Needs | What it compares |
|---|---|---|
| `test/rules/run.py` | ROMS | what the player sees after a pass, with the original in a 48K Spectrum: places to a pixel, angles, speed, score, blocks, capsule, shot, lives, and how often aliens burst. It starts from each state of many games of the original. `host.c` has the few things that may differ, with the reason. `-k` uses the logs of the original that are there |
| `test/next/lockstep.py` | HARNESS, and the logs of `run.py` | whole games of the rules on the Next with the same games on this computer, and the time of a pass |
| `test/next/view.py` | HARNESS, and `art/` | sprite memory and Layer 2 with the pictures of `art/`, pixel by pixel. Numbers choose rounds |
| `test/next/frames.py` | HARNESS | how long each picture takes, in some rounds and in the busiest scene. A scene that changes can have a frame with no new picture |
| `test/next/sound.py` | both | the effects and the tunes with the original's speaker, by the times of its changes. It plays and records no sound |
| `test/next/soak.py` | HARNESS | that long games never stop |
| `test/next/scenes.py` | HARNESS | Layer 2 at the start with the loading screen, and what the player reaches at the ends of a game. It also makes sheets of pictures to look at |

`-60` runs `lockstep.py` and `frames.py` with the video at 60 Hz.

A list in `test/rules/lists/` is a game: `round`; `seed` of a player that follows the ball, and of chance; `miss N`, the player lets one ball in N go; `passes`; `laser N`, the bat gets the laser each N passes; and `poke PASS ADDRESS VALUE` with an address of the original.

`tools/masks.py png` makes `art/` again from the masks and the original.

After a change, run the tests of what changed: the rules need `run.py` and `lockstep.py`, the drawing `view.py` and `frames.py`, the sound `sound.py`, the title and the story `scenes.py`.
