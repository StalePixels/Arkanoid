# Arkanoid

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Arkanoid.nex`. `make release` builds `build/release/Arkanoid.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

Read `docs/map.md` first: it has the rules of the original, and the names in the
code are those of the map.

| Path | What it is |
|---|---|
| `src/main.c` | the order of the scenes, and the time |
| `src/rules/` | the rules, bank `rules` (16). `state.c` has their state, in main memory |
| `src/view/` | bank `view` (17): `view.c` Layer 2, `sprites.c` the things that move |
| `src/menu/` | bank `menu` (18): the title, the high scores, the name, the story |
| `src/ground/` | page `ground` (43): the patterns of the ground, from `data/ground.bin` |
| `src/game/sys.c` | main memory: the interrupt, the sound, the keys, the bytes of the original |
| `src/game/game.h` | the pages above 23, and the calls between the parts |
| `src/game/colours.h` | where the ramps are in the palettes. `tools/art/headers.py` writes it |
| `tools/map/` | the map: `items.py` writes `map.json`, `check.py` decodes it, `pictures.py` writes `gfx/pictures.json`, `dis.py` lists the original's code to `build/map/` |
| `tools/art/` | the programs that paint. `all.sh` runs them all, and makes the masks. `plan.py` has the palettes |

### The rules

`src/rules/` is an engine for the rules in `docs/map.md`. It is written from the map.
Never take a routine of the original into it.

| File | What it is |
|---|---|
| `round.c` | a game, a round, a life, and `rules_pass`, which is 1/50 second |
| `blocks.c` | the grid of blocks, the lights, the points |
| `bat.c` | the bat, capsules, the shot |
| `ball.c` | the balls |
| `alien.c` | the aliens |
| `last.c` | the face of the last round and its shots |

It is portable C. It never draws, and calls only what `rules.h` lists. A ball meets
what its middle comes into, and other things meet by their boxes. The rounds, angles,
directions, widths, points and sounds come from the original's tables through
`orig8`, never from a copy in the source. `docs/map.md` lists the faults of the
original that the game keeps, and a comment is at each.

### Time

A pass takes one frame of 1/50 second. `picture` in `main.c` shows a picture in each
video frame. `elapsed` is the time since the last pass, from the real frames. At
60 Hz it has parts of a pass, and a thing is shown between its last two places. When
a picture takes two frames, the next pass has no picture, so the game stays on time.

### The picture

- Layer 2 is 256 x 192. A new screen is drawn in the bank that is not shown (9 or
  12). During play only the cells that changed are drawn, after the frame interrupt.
- `cell_draw` works out a cell from `grid`, the blocks of the rules. It is the
  one source of how the play area looks.
- The indexes: 1 to 57 the ramps of `plan.py`, 128 to 199 blocks (8 for each kind),
  208 to 215 the ground in the light, 216 to 223 in shadow, 227 transparent.
- The two halves of a block are one under the other in the original and in `blocks`.
- `lights_start` makes lists of the pixels that each step of the light changes, for
  silver and for gold. `turns_put` puts such a list on Layer 2.
- `sprites_start` cuts all pictures in tiles of 16 x 16 at the start. Pattern memory
  is a cache of them. A tile goes in a place that this picture and the last one do
  not use. The interrupt sends the attributes, so no pattern may be uploaded while
  `sprites_ready` is set.
- All palettes are read from the card once, in `view_start`. Nothing is read from the
  card after that.
- A shot and a capsule have each second row from right to left in the original. Their
  masks put that right, so they need no code. `tools/masks.py png` with no mask file
  shows them scrambled.

### The sound

The effects are the original's speaker as samples: `wave` is a ring of levels, one for
each video line, and `sound_frame` writes it. The frame interrupt puts a frame of
levels in the copper's list, and the copper writes one to the DAC at each line.

The original stops for a tune, and so does `tune_play`. `note_play` is a loop with
counted T-states that switches the speaker, at 7 MHz with interrupts off. Keep its
times when you change it. Never make samples of a tune: its two voices take turns at
the speaker far faster than a sample for each line can follow.

### Memory windows

MMU2 and MMU3 are windows for Layer 2, pictures and the original's bytes. A function
maps the window that it uses and does not put it back. `orig8` and `orig_at` change
MMU3. The interrupt uses neither. For a file call, page 10 must be in MMU2 again.

### Arrays in the banks

An array in a 16K bank stands behind a pointer, with `BANK_ARRAY` or `BANK_TABLE` of
`game.h`, which say why. Put them at file level: zsdcc does not give a local `static`
pointer in a bank its first value.
