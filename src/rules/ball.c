/* The balls. A ball goes in steps of about a pixel, as many in a pass as its speed.
 * What it meets is what its middle comes into. */
#include "rules/parts.h"

#define MIDDLE        2                         /* of a ball, from its corner */
#define BAT_LINE      (BAT_Y - 4)               /* y of a ball that meets the bat */
#define LOST_LINE     188
#define PLACE(p)      ((uint8_t)((p) >> 8))

BANK_ARRAY(int16_t, step_x, 12);
BANK_ARRAY(int16_t, step_y, 12);
static uint8_t tops;                            /* hits on blocks from above */
static uint8_t held, holds;                     /* passes that the bat holds the ball, and how often */

#define HOLD_TIME     127
#define FASTER_TIME   1536
#define FASTER_TOPS   20

void angles_load(void)
{
    uint8_t n;
    uint16_t at = O_ANGLES;

    for (n = 0; n != 12; ++n, at += 4) {
        step_y[n] = (int16_t)orig16(at);
        step_x[n] = (int16_t)orig16(at + 2);
    }
}

void balls_start(void)
{
    balls[0].x = 78 << 8;
    balls[0].y = (uint16_t)(BAT_LINE - 1) << 8;
    balls[0].angle = 5;
    balls[0].live = 1;
    balls[1].live = balls[2].live = 0;
    speed = 3;
    clock_life = FASTER_TIME;
    tops = 0;
    held = HOLD_TIME;
    holds = 1;
}

void ball_catch(void)
{
    held = 0;
    holds = 35;
}

void balls_three(void)
{
    uint8_t a = balls[0].angle;

    balls[1] = balls[0];
    balls[2] = balls[0];
    balls[1].angle = a == 11 ? 0 : a + 1;
    balls[2].angle = a ? a - 1 : 11;
}

static uint8_t turned(uint8_t from, uint8_t angle)
{
    return from >= angle ? from - angle : from + 12 - angle;
}

/* Each 20 hits from above the balls get faster and turn a little. */
static void top_hit(void)
{
    uint8_t n;

    if (++tops != FASTER_TOPS)
        return;
    tops = 0;
    if (speed != 7)
        ++speed;
    for (n = 0; n != BALLS; ++n)
        balls[n].angle = balls[n].angle ? balls[n].angle - 1 : 11;
}

/* Whether the middle of the ball is in something, which is then hit. */
static uint8_t meets(uint8_t x, uint8_t y, uint8_t down)
{
    uint8_t n;

    x += MIDDLE;
    y += MIDDLE;
    if (doh) {
        if (!face_at(x, y))
            return 0;
        face_hit();
        return 1;
    }
    n = block_at(x, y);
    if (n == NO_BLOCK)
        return 0;
    if (down)
        top_hit();
    block_hit(n);
    return 1;
}

/* The place on the bat gives the angle. */
static uint8_t bat_meets(ball_t *b)
{
    uint8_t part = bat_wide ? 5 : 4, a;
    int16_t at = PLACE(b->x) - (bat_x - 2);

    if (at < 0 || at >= BAT_W + bat_wide * 4)
        return 0;
    a = 8 - (uint8_t)at / part;
    if (a < 3)
        a = a == 2 ? 3 : a + 2;
    b->angle = a;
    if (speed >= 6)
        --speed;
    tops = 0;
    sound_at = S_BAT;
    if (power == POWER_CATCH && b == balls)
        held = HOLD_TIME;
    return 1;
}

static void ball_lost(ball_t *b)
{
    uint8_t n;

    b->live = 0;
    /* The first ball is always one in play: the bat and the view look at it. */
    for (n = 1; n != BALLS && !balls[0].live; ++n)
        if (balls[n].live) {
            balls[0] = balls[n];
            balls[n].live = 0;
        }
    if (!balls[0].live)
        pass_end = PASS_LOST;
    else if (power == POWER_THREE && !balls[1].live && !balls[2].live)
        power = POWER_NONE;
}

/* Returns whether the bat keeps the ball. */
static uint8_t ball_held(void)
{
    int16_t x;

    if (!held)
        return 0;
    x = PLACE(balls[0].x) + bat_moved;
    if (x < AREA_LEFT)
        x = AREA_LEFT;
    if (x >= AREA_RIGHT - 4)
        x = AREA_RIGHT - 5;
    balls[0].x = (uint16_t)x << 8;
    --held;
    if (held && !(keys & KEY_FIRE))
        return 1;
    held = 0;
    if (!--holds && power == POWER_CATCH)
        power = POWER_NONE;
    return 0;
}

static void ball_go(ball_t *b)
{
    uint8_t n;
    uint16_t to;
    int16_t dx, dy;

    for (n = speed; n; --n) {
        dy = step_y[b->angle];
        to = b->y + dy;
        if (PLACE(to) == BAT_LINE && dy > 0 && bat_meets(b)) {
            b->y = (uint16_t)(BAT_LINE - 1) << 8;
            return;
        }
        if (PLACE(to) >= LOST_LINE) {
            ball_lost(b);
            return;
        }
        if (PLACE(to) < AREA_TOP || meets(PLACE(b->x), PLACE(to), dy > 0))
            b->angle = turned(5, b->angle);
        else
            b->y = to;
        if (pass_end)
            return;

        dx = step_x[b->angle];
        to = b->x + dx;
        if (PLACE(to) < AREA_LEFT || PLACE(to) >= AREA_RIGHT - 4 || meets(PLACE(to), PLACE(b->y), 0))
            b->angle = turned(11, b->angle);
        else
            b->x = to;
        if (pass_end)
            return;
        if (aliens_touch(PLACE(b->x), PLACE(b->y), BALL_SIZE, BALL_SIZE)) {
            /* down on an alien near the bat: up again. Else back. */
            if (PLACE(b->y) > 100 && dy > 0)
                b->angle = turned(5, b->angle);
            else {
                b->angle = turned(11, b->angle) + (chance() & 1);
                if (b->angle == 12)
                    b->angle = 0;
            }
        }
    }
}

void balls_go(void)
{
    uint8_t n;

    if (!--clock_life) {
        clock_life = FASTER_TIME;
        if (speed < 5)
            ++speed;
    }
    for (n = 0; n != BALLS && !pass_end; ++n)
        if (balls[n].live && !(n == 0 && ball_held()))
            ball_go(&balls[n]);
}
