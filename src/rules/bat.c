/* The bat, and what it takes and shoots. */
#include "rules/parts.h"

int8_t bat_moved;
static uint8_t way, run;                        /* the key that moves the bat, and for how many passes */
static uint8_t step, wider;                     /* in the row of widths, and which way */

#define WIDE_STEPS    25
#define BAT_FAR       0x9F                      /* x of a normal bat at the right */

void bat_start(void)
{
    bat_x = 64;
    bat_wide = 0;
    bat_look = 0;
    bat_moved = 0;
    way = run = 0;
    step = wider = 0;
    power = POWER_NONE;
    capsule.on = shot.on = 0;
}

/* The x of the ball that the bat looks at. A fault of the original: for the second
 * ball it takes the place of the third. */
static uint8_t ball_seen(void)
{
    uint8_t n, x = balls[0].x >> 8;
    uint16_t y = balls[0].y & 0xFF00;

    for (n = 1; n != BALLS; ++n)
        if (balls[n].live && (balls[n].y & 0xFF00) >= y) {
            y = balls[n].y & 0xFF00;
            x = balls[2].x >> 8;
        }
    return x;
}

/* 4 pixels, and one more in each pass, away from a ball that is on the other side
 * only 2. */
static uint8_t bat_step(uint8_t to_ball)
{
    if (!to_ball) {
        run = 0;
        return 2;
    }
    return 4 + run++;
}

static void bat_put(int16_t x)
{
    int16_t most = BAT_FAR - bat_wide * 4;

    if (x < AREA_LEFT)
        x = AREA_LEFT;
    if (x > most) {
        if (power == POWER_DOOR) {
            pass_end = PASS_LEAVE;
            return;
        }
        x = most;
    }
    bat_moved = (int8_t)(x - bat_x);
    bat_x = (uint8_t)x;
}

void bat_move(void)
{
    uint8_t middle = bat_x + 10, k = keys & (KEY_LEFT | KEY_RIGHT);

    bat_moved = 0;
    if (demo) {
        if (any_key() || clock_life < 256)
            pass_end = PASS_DEMO;
        else
            bat_put((balls[0].x >> 8) - 6);
        return;
    }
    if (k & KEY_LEFT)
        k = KEY_LEFT;
    if (k != way)
        run = 0;
    way = k;
    if (doh) {
        if (k)
            bat_put(k == KEY_LEFT ? bat_x - 4 : bat_x + 4);
    } else if (k == KEY_LEFT)
        bat_put(bat_x - bat_step(ball_seen() <= middle));
    else if (k)
        bat_put(bat_x + bat_step(ball_seen() > middle));
}

/* The bat gets wider or narrower around its middle. */
void bat_width(void)
{
    uint8_t was = bat_wide;
    int16_t x;

    if (wider) {
        if (step == WIDE_STEPS)
            return;
        ++step;
    } else {
        if (!step)
            return;
        --step;
    }
    bat_wide = orig8(O_WIDTHS + step);
    x = bat_x + (was - bat_wide) * 2;
    if (x < AREA_LEFT)
        x = AREA_LEFT;
    if (x > BAT_FAR - bat_wide * 4)
        x = BAT_FAR - bat_wide * 4;
    bat_x = (uint8_t)x;
}

/* ---- capsules ---- */

enum { SLOW, CATCH, EXPAND, THREE, EXIT, LASER, BAT_MORE };

static void capsule_take(void)
{
    uint8_t kind = capsule.kind;

    bat_look = 0;
    power = POWER_NONE;
    wider = 0;
    if (kind == SLOW)
        speed = (speed >> 1) + 1;
    else if (kind == CATCH) {
        power = POWER_CATCH;
        ball_catch();
    } else if (kind == EXPAND) {
        wider = 1;
        sound_at = S_GROW;
    } else if (kind == THREE) {
        power = POWER_THREE;
        balls_three();
    } else if (kind == EXIT)
        power = POWER_DOOR;
    else if (kind == LASER) {
        power = POWER_LASER;
        bat_look = 1;
    } else
        life_more();
    thousand();
}

void capsule_go(void)
{
    if (!capsule.on)
        return;
    ++capsule.y;
    if (capsule.y == BAT_Y + 8) {
        capsule.on = 0;
        return;
    }
    /* A fault of the original: a wide bat takes no more than a normal one. */
    if (capsule.y >= BAT_Y && capsule.x + 12 >= bat_x && capsule.x < bat_x + 21) {
        capsule.on = 0;
        capsule_take();
    }
}

/* ---- the shot ---- */

/* Two beams. A fault of the original: they
 * break one block, the one in the middle first. */
void shot_go(void)
{
    uint8_t b, x;

    if (!shot.on) {
        if (power != POWER_LASER || !(keys & KEY_FIRE))
            return;
        shot.on = 1;
        shot.x = (bat_x + 4) & 0xFE;
        shot.y = BAT_Y;
        sound_at = S_SHOT;
    }
    shot.y -= 8;
    if (shot.y < AREA_TOP) {
        shot.on = 0;
        return;
    }
    x = shot.x + 8;
    if (!solid_at(x, shot.y)) {
        x = shot.x;
        if ((x & 7) >= 6)
            x += 16;                            /* the right beam is in the next cell */
        if (!solid_at(x, shot.y))
            return;
    }
    shot.on = 0;
    b = block_at(x, shot.y);
    if (b != NO_BLOCK)
        block_hit(b);
}
