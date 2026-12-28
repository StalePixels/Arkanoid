# The map of the original

`original/Arkanoid.tap` is the 48K Spectrum game, 47081 bytes. This page says where each thing is and how the game behaves. `tools/map/map.json` has every item with its offset, address and format, and `tools/map/check.py` decodes them all to `build/map/`. Addresses are those of the running original. Numbers with `0x` are hexadecimal.

## The tape

| Offset of the data | Length | Loads to | What |
|---|---|---|---|
| 24 | 226 | | BASIC. It loads the next part and starts it at 0xFF37 |
| 275 | 1770 | 0xF916 | the loader |
| 2049 | 14 | 0xA000 | a mark, covered later |
| 2067 | 6912 | 0x4000 | the loading screen |
| 8983 | 8000 | 0x88B8 | code |
| 16987 | 2 | 0xFE04 | changes the loader |
| 16993 | 4 | 0xFE3C | changes the loader |
| 17001 | 20080 | 0xA7E4 | pictures, texts, tunes |
| 37085 | 26 | 0xFF63 | the end of the loader: SP 0xFDE7, jump to 0x8000 |
| 37115 | 9000 | 0x61D7 | rounds, tables of the aliens, letters, code |
| 46119 | 961 | 0x84FF | code |

Nothing is packed or scrambled. A later block covers the ends of the ones before it. `tools/map/orig.py` gives the memory, with the offset in the file for each byte.

The start copies 0x61F0 to 0x7AFF down to 0x5EF0. So the rounds and the tables of the aliens run at an address that is 0x300 less than the one they load to. `LEVELS_MOVED` in the code is this number.

The code changes itself: the call at 0x8402 goes to the bat of the player or to that of the demonstration, and the calls at 0xF3D1 and 0xF139 go to what the title or the story does after each note.

## Pictures

One bit for each pixel, top row first, no masks. The game XORs them on the screen.

A thing that moves has a copy for each place in a byte. The copies are not in the new game, because a sprite goes to any pixel.

| Thing | Where | Format |
|---|---|---|
| bat | 0xA000 + frame x 0x200 + (x AND 7) x 64 | 4 bytes x 12 rows. Frame 0 normal, 1 laser, 2 to 6 it breaks up |
| wide bat | 0xAFD0 + width x 0x240 + ((x AND 7) + 1) x 72 | 6 x 12, widths 1 to 4 |
| ball | 0xEB54 + (x AND 7) x 10 | 2 x 5 |
| shot | 0xB000 + (x AND 6) x 12 | 3 x 8, each second row from right to left |
| capsule | 0xB080 + kind x 64 + (y / 4 AND 3) x 16 | 2 x 8, each second row from right to left |
| aliens | a table of addresses in the head of the round | 2 bytes wide, 3 for the copy at 6 pixels |
| an alien bursts | the table at 0xEA9C | 2 or 3 x 11 |
| exit at the side | 0xA030 and 0xA0B0, in the spare bytes of the bat | 1 x 16, two frames |
| face | 0xDA10 | 7 x 80 |
| its mouth | 0xD866 + n x 72, n 1 to 5 | 3 x 20 |
| logo | 0xDC40 | 20 x 64 |
| ship | 0xE140 | 19 x 88 |
| panel | 0xBCA0, 0xBD30, 0xBDC0 | 6 x 24: SCORE, HI, ROUND |
| digits | 0xBC00 | 1 x 16 each |
| letters | 0x7C00 | 8 x 8 each: 0 to 9, comma, stop, quote, A to Z, two halves of a block, thirteen pieces of the border |

The rows 8 to 11 of a bat are its shadow. In the logo and the ship a set bit is what is behind them.

`check.py` names the bytes that are in no item. They are spare rows after the pictures of the aliens, bytes around the mouths, two bytes between routines, and bytes before the first wide bat. No code uses them, and neither do the items `unused/`: a monitor program and old copies of tables.

## The screen

256 x 192. The play area is the left 24 columns of 8 x 8 cells, with the border in its first row, first column and last column. The other 8 columns are the panel: SCORE at y 1, its digits at 32, HI at 49, its digits at 80, bats that are left at 104 and 120, ROUND at 129, its number at 160.

Blocks are 2 cells wide and 1 cell high, in 11 columns from cell column 1 and 15 rows from cell row 3. A block has its first row and first column free.

The ground has the colour of the round. A cell of ground is dark when the cell up and left of it is not ground.

A second colour map at 0x7800 is the one that the rules read. In it the low three bits are 0 for ground.

## Rounds

33 rounds of 187 bytes from 0x5EF0. Round 33 is the last, and has only the first six bytes.

| Byte | What |
|---|---|
| 0 | colour of the ground: 0x48 blue, 0x50 red, 0x40 black |
| 1 | bytes in the table of the alien for each of its four places in a byte. Half of it is the number of frames |
| 2 | colour of the alien, as a mask |
| 3 | rows of the alien |
| 4, 5 | address of the table of the alien |
| 6 | hits that a silver block needs: 2 at first, one more each 8 rounds |
| 7 on | 15 rows of 12 bytes. The last byte of a row is not used |

The low four bits of a block are its kind, the high four its capsule plus 1.

| Kind | Block | Points |
|---|---|---|
| 0 | none | |
| 6 | gold, never breaks | |
| 7 | silver | 100 |
| 9 to 15 | blue 70, red 80, magenta 90, green 110, cyan 120, yellow 130, white 100 | |

The points are at 0x9F0B, two decimal digits for the tens.

## Time

The loop at 0x83DF is a pass, and takes one frame. It waits in 0x848F for the beam to reach the picture, which it sees in the floating bus. Every rate below is for each pass.

Between the passes: 10 frames after the last block, 7 pictures of 5 frames when the bat breaks up, 2 frames for each of 33 steps out of the exit, then 20.

## A pass

1. Draw the balls, the aliens and the capsule.
2. The shot moves and hits.
3. The light on blocks goes on by a picture.
4. Draw the bat. Move the capsule, and give it to the bat.
5. Move the aliens. A new one, perhaps.
6. Read the keys. Move the bat, then the balls.
7. The bat gets wider or narrower.
8. Count for the speed of the balls.
9. Wait, with the sound of this frame.
10. Erase the capsule, then the aliens, and look at what was under each of them. Erase the balls and the bat.

### Chance

The refresh register R, bit 0. It decides whether a block drops its capsule, whether an alien turns, and the angle of a ball after an alien.

### The bat

x from 8 to 159 less four times its width. It is at y 176, 24 pixels wide, 12 high with its shadow.

Left: 4 pixels, and one more in each pass while the key is down. When the lowest ball is right of the middle of the bat (x + 10), only 2. Right is the same the other way round, but it starts at 4 and then goes up by 1.

A wide bat goes through the widths at 0x960F, one step a pass, to 4 x 4 pixels more. It stays in its middle.

### The ball

12 angles. The table at 0xEA2C has y, then x, in 1/256 pixels. The speed is the number of steps in a pass: 3 at the start of a life. It goes up by 1, to 5, each 1536 passes, and by 1, to 7, each 20 hits on the top of a block with no bat between. The second way also turns each ball by one angle.

The new angle is 5 less the angle at the top or bottom of a thing, and 11 less the angle at a side. The walls are at x 7 and 180, and the top at y 7.

A ball meets a block when its place reaches the edge of a cell. The cell is that of its place plus 2.

At y 172 the ball meets the bat when it is from x - 2 to x + 21 plus the width. The place on the bat gives the angle: 8 at the left end, less 1 for each 4 pixels (5 on a wide bat), but 1 more under 3, two times. A speed of 6 or 7 goes down by 1. At y 188 the ball is lost.

At the start of a life the ball stays on the bat for 128 passes, or until fire.

### Capsules

A capsule falls 1 pixel a pass. One at a time, and none while there are three balls or the exit is open. The bat can take it at y 176 to 183. Each gives 1000 points, and takes away what the last one gave.

| Kind | Letter | Effect |
|---|---|---|
| 0 | S | speed is half of itself, plus 1 |
| 1 | C | the bat holds the ball, 35 times |
| 2 | E | a wide bat |
| 3 | D | three balls |
| 4 | B | the exit at the right side opens |
| 5 | L | laser |
| 6 | P | a bat more |

### The shot

Fire starts it at y 176, 8 pixels up in a pass. It is two beams, but it hits one block: the one at its middle byte, or else the one at its left, or at its right when x AND 6 is 6.

### Aliens

The head of a round gives their look. They come from the two doors at the top, in turn. After 2048 passes of a round there can be one, then one more each 512 passes, to three.

An alien comes in 1 pixel a pass, to y 8. Then it flies in 8 directions, from the table at 0xEA8C. When something is in its way it turns by a quarter, the way that bit 0 of the clock's high byte says, and tries again. From y 72 on it can turn by an eighth each 14 passes. When it has flown for 15 passes and is in the middle of a column of blocks (2 or 3 pixels from its left side), with a block beside the next row and none in it, it goes down. Two aliens that meet turn round.

An alien bursts when any pixel is under it as it is erased: a ball, the bat, the shot or a block. A ball that touches it gets a new angle: 5 less its angle when the alien is under y 100 and the ball goes down (angles 0 to 2 and 9 to 11), else 11 less its angle, and by chance 1 more. The shot ends too. An alien that comes in meets nothing. 100 points after its burst, 7 pictures of 6 passes.

### The last round

A face of 7 x 10 cells from column 8, row 5. It takes 30 hits. Its mouth opens and closes, then it shoots three times, 15 passes apart. A shot falls 2 pixels a pass from x 92, y 82, and goes 9/512 of a pixel to the side for each pixel that the bat was from x 88. Then the mouth moves for 40 passes. It takes the bat when it touches it. The bat moves 4 pixels a pass, and has no capsules.

### Lives and scores

5 bats. One more at 20000 points, and at each 100000 after that. The panel shows at most four.

When the bat goes out by the exit, each block that is left gives its points once, gold ones too.

The six scores are at 0xE976, 26 bytes each: a name of 13 letters, the round, spaces, 0xFF, six digits. A name has at most 6 letters.

The name that the text at 0x9570 starts with is a cheat: after a game, SPACE plays the last round again.

## Controls

| | Keys | Joystick |
|---|---|---|
| Left | 1, or CAPS SHIFT to V | left |
| Right | 2, or SPACE to B | right |
| Fire | 5, A to G, or H to ENTER | button |

The title and the name are looked at once for each note of the tune, so a key must be down for about a sixth of a second.

The title plays its tune four times. Then the demonstration plays the next round for up to 1281 passes.

## Sound

The speaker only.

**In play** a sound is a row of periods, one for each frame, up to a 0. The speaker changes each 246 T-states x period while the beam is in the picture, and stays as it is in the border. A new sound replaces the old one. The rows are the items `sound/`.

**The four tunes** have two voices. Each has its own player with the same code: start of a life 0xF000, story 0xF129, end of a game 0xF296, title 0xF3C1. A note plus 12 is an index in the table of periods. A loop of the player is 96 T-states: the speaker follows the first voice for 53 of them and the second for 43, and a voice changes after `period` loops. A note is (256 - time) x 256 loops. A period of 1 is no note. When both voices have none, the player waits in another loop, a little shorter. The value 0x40 ends the tune.

## Faults of the original

The new game has those that a player can see:

- A capsule meets a wide bat as if it was a normal one: only 33 pixels from x - 12 count.
- The bat looks at the third ball where it should look at the second. With three balls it then sometimes moves at the wrong one of its two speeds.
- The shot has two beams and hits one block.

One is different: an alien with something on all four sides would stop the original. In the new game it stays where it is.
