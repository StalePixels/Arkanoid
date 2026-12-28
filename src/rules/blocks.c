/* The blocks, and the points. */
#include "rules/parts.h"

BANK_ARRAY(uint8_t, hits, BLOCKS);              /* that a silver block still needs */
BANK_ARRAY(uint8_t, drops, BLOCKS);             /* the capsule in a block, plus 1 */

/* ---- points ---- */

void life_more(void)
{
    sound_at = S_LIFE;
    ++lives;
}

/* Adds 1 to the digit n of the score. A bat more at 20000, and at each 100000 after. */
static void digit_up(uint8_t n)
{
    ++score[n];
    if (score[n] == 10) {
        score[n] = 0;
        if (n)
            digit_up(n - 1);
    } else if (n == 1 && score[1] == 2)
        life_more();
}

void thousand(void)
{
    score_new = 1;
    digit_up(2);
}

void points(uint8_t tens)
{
    uint8_t n;

    score_new = 1;
    for (n = tens >> 4; n; --n)
        digit_up(3);
    for (n = tens & 15; n; --n)
        digit_up(4);
}

/* ---- the grid ---- */

uint8_t block_at(int16_t x, int16_t y)
{
    uint8_t n, row, column;

    if (y < BLOCKS_TOP || y >= BLOCKS_TOP + ROWS * BLOCK_H || x < AREA_LEFT || x >= AREA_RIGHT)
        return NO_BLOCK;
    row = (uint8_t)(y - BLOCKS_TOP) >> 3;
    column = (uint8_t)(x - AREA_LEFT) >> 4;
    n = row * COLUMNS + column;
    return grid[n] ? n : NO_BLOCK;
}

uint8_t solid_at(int16_t x, int16_t y)
{
    return x < AREA_LEFT || x >= AREA_RIGHT || y < AREA_TOP || block_at(x, y) != NO_BLOCK;
}

static void light_start(uint8_t n)
{
    light[n] = 1;
    lights_on = 1;
}

static void capsule_drop(uint8_t n)
{
    if (!drops[n] || capsule.on || power == POWER_THREE || power == POWER_DOOR)
        return;
    if (chance() & 1)
        return;
    capsule.on = 1;
    capsule.kind = drops[n] - 1;
    capsule.x = AREA_LEFT + n % COLUMNS * BLOCK_W;
    capsule.y = BLOCKS_TOP + n / COLUMNS * BLOCK_H;
}

void block_hit(uint8_t n)
{
    uint8_t kind = grid[n];

    sound_at = S_HARD;
    if (kind == GOLD) {
        light_start(n);
        return;
    }
    if (kind == SILVER) {
        if (light[n])                           /* nothing hurts it while it shines */
            return;
        if (--hits[n]) {
            light_start(n);
            return;
        }
        kind = 7;
    }
    sound_at = S_BREAK;
    points(orig8(O_POINTS + kind));
    grid[n] = 0;
    light[n] = 0;
    if (gone_n != GONE_MOST)
        gone[gone_n++] = n;
    capsule_drop(n);
    if (!--blocks_left)
        pass_end = PASS_CLEAR;
}

/* The light takes 8 passes. */
void lights_go(void)
{
    uint8_t n;
    uint8_t *l = light;

    if (!lights_on)
        return;
    lights_on = 0;
    for (n = BLOCKS; n; --n, ++l)
        if (*l) {
            ++*l;
            if (*l == 9)
                *l = 0;
            else
                lights_on = 1;
        }
}

/* The blocks of the round. The light runs over the hard ones first. */
void blocks_load(void)
{
    uint16_t from = O_LEVELS + (uint16_t)round_no * LEVEL_SIZE + LEVEL_HEAD;
    uint8_t row, column, n = 0, v;

    blocks_left = 0;
    lights_on = 0;
    for (row = 0; row != ROWS; ++row, from += LEVEL_ROW)
        for (column = 0; column != COLUMNS; ++column, ++n) {
            grid[n] = light[n] = drops[n] = 0;
            if (doh)
                continue;
            v = orig8(from + column);
            drops[n] = v >> 4;
            v &= 15;
            if (!v)
                continue;
            if (v == 6)
                grid[n] = GOLD;
            else if (v == 7) {
                grid[n] = SILVER;
                hits[n] = level[L_HARD];
            } else
                grid[n] = v - 8;                /* 9 to 15 are the seven colours */
            if (v != 6)
                ++blocks_left;
            if (grid[n] >= SILVER)
                light_start(n);
        }
}

void *leave_points(void)
{
    uint8_t n;

    for (n = 0; n != BLOCKS; ++n)
        if (grid[n])
            points(orig8(O_POINTS + (grid[n] == GOLD ? 6 : grid[n] == SILVER ? 7 : grid[n])));
    return 0;
}
