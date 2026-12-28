/* The state of the rules, in main memory. */
#include "rules/rules.h"

uint8_t grid[BLOCKS];
uint8_t light[BLOCKS];
uint8_t lights_on, blocks_left;
uint8_t bat_x, bat_wide, bat_look, power;
ball_t balls[BALLS];
alien_t aliens[ALIENS];
falling_t capsule, shot;
uint8_t speed, door, door_open, keys;
uint16_t clock_life;
uint8_t lives, round_no;
uint8_t score[6];
uint8_t best[6];
uint8_t level[LEVEL_HEAD];
uint16_t sound_at;
uint8_t demo;
uint8_t doh, doh_hits, doh_mouth, doh_glow, doh_wait;
uint8_t gone_n, gone[GONE_MOST];
uint8_t score_new;
