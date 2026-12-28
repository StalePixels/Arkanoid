/* What the files of bank view share. */
#ifndef VIEW_H
#define VIEW_H

#include "game/game.h"
#include "game/colours.h"

/* Original addresses of texts and tables. */
#define O_TEXT_ROUND  0x9F04
#define O_TEXT_OVER   0x9585
#define O_BORDER_TOP  0xEA5C
#define O_BORDER_SIDE 0xEA74
#define O_DISSOLVE    0x9F35

#define WHITE_RAMP    (RAMP_METAL + 1)      /* six colours, as the other ramps */

void sprites_start(void);           /* cuts the pictures in tiles */
void sprites_new(void);             /* no thing was there before */
void sprites_pass(uint8_t bat_only);
void sprites_make(uint16_t part);

#endif
