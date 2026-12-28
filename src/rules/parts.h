/* What the parts of the rules share. */
#ifndef PARTS_H
#define PARTS_H

#include "game/bank.h"
#include "rules/rules.h"

extern uint8_t pass_end;                            /* PASS_ of this pass */

/* blocks.c */
uint8_t block_at(int16_t x, int16_t y);         /* the block with this pixel, or NO_BLOCK */
uint8_t solid_at(int16_t x, int16_t y);         /* a block or the border */
void block_hit(uint8_t n);
void blocks_load(void);
void lights_go(void);
void points(uint8_t tens);                      /* two decimal digits */
void thousand(void);
void life_more(void);

/* bat.c */
void bat_start(void);
void bat_move(void);
void bat_width(void);
void capsule_go(void);
void shot_go(void);
extern int8_t bat_moved;                        /* pixels in this pass */

/* ball.c */
void angles_load(void);
void balls_start(void);
void balls_three(void);
void ball_catch(void);
void balls_go(void);

/* alien.c */
void aliens_start(void);                        /* of a round */
void aliens_go(void);
uint8_t aliens_touch(int16_t x, int16_t y, uint8_t w, uint8_t h);   /* bursts one there */

/* last.c */
void face_start(void);
uint8_t face_at(int16_t x, int16_t y);
void face_hit(void);
void face_go(void);

#endif
