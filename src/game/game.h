/* What the parts of the program share: the pages, main memory, and the calls
 * into the banks. The rules are in rules/rules.h. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/bank.h"
#include "rules/rules.h"

/* --- pages above 23 --------------------------------------------------------
 *
 * 18 to 20    Layer 2: one screen (bank 9). 21 to 23 are free
 * 24 to 26    the other screen (bank 12). A new screen is drawn on the one that
 *             is not shown
 * 28, 29      SPO/OGE: where the files are on the card
 * 32, 33      bank rules (16)
 * 34, 35      bank view (17)
 * 36, 37      bank menu (18)
 * 40 to 42    SPO/OGE: pages boot and disk, and the index of the pictures
 * 43          the patterns of the ground, page ground
 * 48 to 52    the original from 0x6000, group game
 * 53 to 61    the finished pictures of group game
 * 64 to 67    the sprites, cut in tiles of 16 x 16
 */
#define BANK_RULES    16
#define BANK_VIEW     17
#define BANK_MENU     18
#define PAGE_GROUND   43
#define PAGE_ORIG     DATA_GAME
#define ORIG_FIRST    0x6000
#define PAGE_TILES    64
#define TILES_MAX     128
#define L2_A          9             /* 16K banks */
#define L2_B          12

/* MMU2 and MMU3 are windows. A function that uses one maps it first, and
 * nothing expects to find it as it was. */
#define WIN_TO        0x4000        /* MMU2: what is written */
#define WIN_FROM      0x6000        /* MMU3: what is read */

/* --- main memory: sys.c ----------------------------------------------------*/

void sys_start(void);
extern volatile uint8_t ticks;      /* frame interrupts */
extern uint8_t hz60;
void tick_wait(void);               /* for the next frame interrupt */
void frames_wait(uint8_t n);        /* n frames of 1/50 second, at 60 Hz too */

/* Sprites for the next interrupt: 4 bytes each, sprite_n of them. Fill them,
 * then set sprites_ready. */
#define SPRITES_MAX   63
extern uint8_t sprite_bytes[SPRITES_MAX * 4];
extern volatile uint8_t sprite_n, sprites_ready;
void sprites_hide(void);

uint8_t row_read(uint8_t high);     /* the keys that are down in rows of port 0xFE */

/* Sound: the speaker of the original as samples, one for each video line. */
void sound_frame(uint8_t period);   /* a frame of the tone, or of silence with 0 */
void frames_sound(uint8_t n);       /* n frames with the sound of the rules */

/* Plays a tune of the original on the speaker, to its end. Nothing else runs during
 * a note. After each note it calls `each`, a
 * function in the 16K bank `bank`. The tune stops when that returns not 0, and
 * tune_play returns what it returned. */
#define TUNE_START    0
#define TUNE_STORY    1
#define TUNE_OVER     2
#define TUNE_TITLE    3
uint8_t tune_play(uint8_t tune, sp_far16_fn_t each, uint8_t bank);

/* --- bank view -------------------------------------------------------------*/

void *view_start(void);             /* after the pictures are in RAM */
void *view_round(void);             /* the whole screen of a round */
void *view_life(void);              /* the bat, and the number of the round */
void *view_begin(void);             /* the number goes, and play begins */
void *view_pass(void);              /* the state after a pass is what to show */
void *view_make(void *part);        /* sprites, `part` of 256 of the way to that state */
void *view_draw(void);              /* what changed on Layer 2 */
void *view_bat(void);               /* the bat alone */
void *view_over(void);              /* the end of a game */
void *view_dissolve(uint8_t n);     /* step n, 0 to 15, of the end of the last round */
void *view_palette(void);           /* the colours of a round */

/* Layer 2 for the other banks. They draw through main memory: see far.c. */
void *title_screen(void);           /* the logo, on a new screen */
void *story_screen(void);           /* the ship */
void *screen_new_show(void);        /* what was drawn is shown */
typedef struct { uint8_t x, y, glyph, ramp, back; } letter_t;
extern letter_t letter;
void *letter_put(void);             /* draws `letter` */
extern uint8_t box_y, box_h;
void *box_clear(void);              /* rows box_y to box_y + box_h - 1 are black */

/* --- bank menu -------------------------------------------------------------*/

void *menu_start(void);
#define TITLE_GAME    1
#define TITLE_DEMO    2
#define TITLE_AGAIN   3             /* the same round again: the cheat */
void *title_run(void);              /* returns one of these */
void *story_run(void *text);        /* the story, or the end of the game */

#endif
