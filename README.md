# Arkanoid

The Spectrum game of 1987 as a program of its own for the ZX Spectrum Next. It is the same game, with the same rounds, rules, speed and controls. The pictures have 256 colours, everything that moves is a hardware sprite, and each video frame shows a new picture.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title with the high scores"> <img src="docs/screenshots/laser.png" width="256" height="192" alt="Round 3: a bat with a laser, a falling capsule and three aliens"> <img src="docs/screenshots/last-round.png" width="256" height="192" alt="The last round: the face shoots at the bat">

You need the original game as `Arkanoid.tap`. The program reads its rounds, texts, tunes and pictures from that file, and has none of them itself. You must own the original or be allowed to use it.

## Get the game

The game is on SPUN, the Next's package manager: [Arkanoid Enhancer](https://spun.nextbestnetwork.com/catalogue/e6540w). On a Next with SPUN:

```
.spun get e6540w
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/e6540w/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/arkanoid](https://www.stalepixels.com/dev/spooge/arkanoid/).

## Play

Put `Arkanoid.nex` in a folder on the SD card and start it from the NextZXOS Browser. If `Arkanoid.tap` is not in the same folder, the program downloads it once, over WiFi.

Break all the blocks. Silver ones need more than one hit, and gold ones never break. Capsules fall from some blocks, and your bat takes them:

| Letter | |
|---|---|
| S | the ball is slower |
| C | the bat holds the ball until you fire |
| E | a wider bat |
| D | three balls |
| B | a way out at the bottom right |
| L | a laser. Fire shoots |
| P | a bat more |

| | Left | Right | Fire |
|---|---|---|---|
| Keyboard | 1, or CAPS SHIFT to V | 2, or SPACE to B | 5, A to G, or H to ENTER |
| Kempston joystick | left | right | button |

Any key starts a game. Hold it until the title goes. With a high score you give a name: left and right change the letter, fire takes it, and ENTER ends the name.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Arkanoid.nex
make release    build/release/Arkanoid.nex
```

The build does not need the original. The tools for the pictures and the tests do: put `Arkanoid.tap` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
