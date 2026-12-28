/* The rules of the game, in bank rules. They change the state below and never
 * the screen. docs/map.md has the rules and the names. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* Places in the original, as it runs. The rounds and the tables of the aliens
 * are at LEVELS_MOVED more in the file: the original moves them down first. */
#define LEVELS_MOVED  0x0300
#define O_LEVELS      (0x5E35 + LEVELS_MOVED)   /* round n is at + n * LEVEL_SIZE */
#define LEVEL_SIZE    187
#define LEVEL_HEAD    7
#define LEVEL_ROW     12
#define O_BURST       0xEA9C
#define O_DIRECTIONS  0xEA8C
#define O_ANGLES      0xEA2C
#define O_LIGHT       0xEAD4
#define O_WIDTHS      0x960F
#define O_POINTS      0x9F0B

/* Sounds: a period for each frame, up to a 0. The address is 1 before the first. */
#define S_NONE        0x9592
#define S_HARD        0x9597
#define S_BREAK       0x959C
#define S_SHOT        0x95A1
#define S_GROW        0x95AC
#define S_LIFE        0x95C1
#define S_ALIEN       0x95DF
#define S_BAT         0x95EC
#define S_LOST        0x95FB
#define S_LEAVE       0x9604
#define S_DOH         0x9F13
#define S_DISSOLVE    0x9F2E

#define KEY_RIGHT     0x01
#define KEY_LEFT      0x02
#define KEY_FIRE      0x10

/* --- the play area, in pixels ----------------------------------------------*/
#define AREA_LEFT     8
#define AREA_RIGHT    184                       /* the first pixel of the border */
#define AREA_TOP      8
#define BLOCKS_TOP    24
#define BLOCK_W       16
#define BLOCK_H       8
#define ROWS          15
#define COLUMNS       11
#define BLOCKS        (ROWS * COLUMNS)
#define NO_BLOCK      0xFF

/* A block of grid: 0 none, 1 to 7 the colours, then the two that take more */
#define SILVER        8
#define GOLD          9
extern uint8_t grid[BLOCKS];
extern uint8_t light[BLOCKS];                   /* 0, or the step of the light, 1 to 8 */
extern uint8_t lights_on;                       /* a light runs somewhere */
extern uint8_t blocks_left;                     /* without the gold ones */

/* --- the things ------------------------------------------------------------*/
#define BAT_Y         176
#define BAT_W         24                        /* and 4 for each step of bat_wide */
#define BALL_SIZE     5
#define BEAM_2        15                        /* of the shot, from its first beam. 3 wide each */
#define BALLS         3
#define ALIENS        3
#define ALIEN_W       11                        /* what must be free for it to pass */

typedef struct {
    uint16_t x, y;                              /* 1/256 pixels */
    uint8_t angle;                              /* 0 to 11 */
    uint8_t live;
} ball_t;

enum { ALIEN_NONE, ALIEN_COMES, ALIEN_FLIES, ALIEN_BURSTS, ALIEN_SHOT };
typedef struct {
    int16_t x, y;                               /* pixels. y can be over the screen */
    uint8_t state;
    uint8_t frame;
    uint8_t direction;                          /* 0 to 7 */
    uint8_t time;
    int16_t part, side;                         /* ALIEN_SHOT: 1/512 pixels */
} alien_t;

/* What the bat has from a capsule */
enum { POWER_NONE, POWER_LASER, POWER_CATCH, POWER_THREE, POWER_DOOR };

typedef struct { uint8_t on, x, y, kind; } falling_t;

extern uint8_t bat_x, bat_wide;
extern uint8_t bat_look;                        /* 0 normal, 1 laser, 2 to 6 it breaks */
extern uint8_t power;
extern ball_t balls[BALLS];
extern alien_t aliens[ALIENS];
extern falling_t capsule, shot;
extern uint8_t speed;                           /* steps of a ball in a pass */
extern uint8_t door, door_open;                 /* cell column of the last door */
extern uint8_t keys;
extern uint16_t clock_life;                     /* passes to the next faster ball */

extern uint8_t lives, round_no;
extern uint8_t score[6];                        /* digits, the last one is always 0 */
extern uint8_t best[6];
extern uint8_t level[LEVEL_HEAD];               /* the head of the round */
#define L_COLOUR      0
#define L_FRAMES      1                         /* two for each frame */
#define L_ALIEN_ROWS  3
#define L_ALIEN       4                         /* and 5: the address of its table */
#define L_HARD        6
extern uint16_t sound_at;
extern uint8_t demo;

/* The last round */
#define ROUND_DOH     33
#define FACE_X        64
#define FACE_Y        40
#define FACE_W        56
#define FACE_H        80
extern uint8_t doh;
extern uint8_t doh_hits;                        /* that are left */
extern uint8_t doh_mouth;                       /* 0, or 1 to 39 while it moves */
extern uint8_t doh_glow;                        /* 5 when it was hit, down to 0 */
extern uint8_t doh_wait;                        /* passes to its first shot */

/* What the view has to know of a pass */
#define GONE_MOST     8
extern uint8_t gone_n, gone[GONE_MOST];         /* blocks that went */
extern uint8_t score_new;

/* What ends a pass */
#define PASS_ON       0
#define PASS_LOST     1                         /* the bat is lost */
#define PASS_CLEAR    2                         /* no block is left */
#define PASS_LEAVE    3                         /* the bat goes through the exit */
#define PASS_WON      4                         /* the last round is won */
#define PASS_DEMO     5                         /* the demonstration is over */

/* Bank rules. The main program calls these. */
void *rules_start(void);
void *game_new(void);
void *round_new(void);                          /* the round after round_no */
void *life_new(void);                           /* the bat and the ball at their start */
void *rules_pass(void);                               /* returns PASS_ */
void *things_clear(void);
void *leave_points(void);
void *sound_next(void);                         /* the period for this frame, or 0 */

/* What the rules need from outside */
uint8_t orig8(uint16_t a);
#define orig16(a) ((uint16_t)(orig8(a) | (uint16_t)orig8((a) + 1) << 8))
uint8_t chance(void);                           /* bit 0 is by chance */
uint8_t keys_read(void);
uint8_t any_key(void);

#endif
