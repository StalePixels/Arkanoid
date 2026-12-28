/* The aliens. */
#include "rules/parts.h"

#define DOOR_LEFT     6                         /* cell columns of the two doors */
#define DOOR_RIGHT    15
#define FIRST_TIME    2048                      /* passes to the first, */
#define NEXT_TIME     512                       /* and to each more */
#define TURN_TIME     6                         /* passes for a frame */
#define BURST_FRAMES  7
#define LOW           72                        /* from here on it can turn by itself */

#define CORNER        2                         /* its pictures are empty there */

static uint16_t clock_round;
static uint8_t frame_time;

void aliens_start(void)
{
    clock_round = 0;
    frame_time = TURN_TIME;
}

static uint8_t rows(void) { return level[L_ALIEN_ROWS]; }

static void burst(alien_t *a)
{
    a->state = ALIEN_BURSTS;
    a->frame = 0;
    sound_at = S_ALIEN;
}

/* A box touches an alien when they share more than the empty corners of it. */
uint8_t aliens_touch(int16_t x, int16_t y, uint8_t w, uint8_t h)
{
    alien_t *a = aliens;
    uint8_t n;

    for (n = ALIENS; n; --n, ++a)
        if (a->state == ALIEN_FLIES && x + w > a->x + CORNER && x < a->x + ALIEN_W + 1 - CORNER
            && y + h > a->y + 1 && y < a->y + rows() - 1) {
            burst(a);
            return 1;
        }
    return 0;
}

/* Whether an alien at this place has nothing in its way. */
static uint8_t free_at(int16_t x, int16_t y)
{
    int16_t right = x + ALIEN_W - 1, low = y + rows() - 1, at;

    for (at = y;; at += BLOCK_H) {
        if (at > low)
            at = low;
        if (solid_at(x, at) || solid_at(right, at) || solid_at(x + 5, at))
            return 0;
        if (at == low)
            return 1;
    }
}

static int8_t course(uint8_t direction, uint8_t y) { return (int8_t)orig8(O_DIRECTIONS + direction * 2 + y); }

static uint8_t meets_other(const alien_t *a, int16_t x, int16_t y)
{
    const alien_t *o = aliens;
    uint8_t n;
    int16_t dx, dy;

    for (n = ALIENS; n; --n, ++o) {
        if (o == a || o->state < ALIEN_COMES || o->state > ALIEN_FLIES)
            continue;
        dx = o->x - x;
        dy = o->y - y;
        if (dx > -14 && dx < 14 && dy > -(int16_t)rows() && dy < rows())
            return 1;
    }
    return 0;
}

static void fly(alien_t *a)
{
    uint8_t tries, inside = (uint8_t)(a->x - AREA_LEFT) & (BLOCK_W - 1);
    int16_t x, y, under = (a->y & ~7) + 2 * BLOCK_H;

    ++a->time;
    /* a way down between blocks */
    if (a->time > 15 && (inside == 2 || inside == 3) && !solid_at(a->x, under)
        && (solid_at(a->x - BLOCK_H, under) || solid_at(a->x + 2 * BLOCK_H, under))) {
        a->direction = 0;
        a->time = 0;
    } else if (a->time > 14 && a->y >= LOW) {
        a->time = 0;
        if (chance() & 1)
            a->direction = (a->direction + 1) & 7;
    }
    for (tries = 4; tries; --tries) {
        x = a->x + course(a->direction, 0);
        y = a->y + course(a->direction, 1);
        if (free_at(x, y))
            break;
        a->direction = (a->direction + (clock_round & 256 ? 2 : 6)) & 6;
        a->time = 0;
    }
    if (!tries)
        return;                                 /* it is shut in */
    if (meets_other(a, x, y)) {
        a->direction = (a->direction & 6) ^ 4;
        a->time = 0;
        return;
    }
    a->x = x;
    a->y = y;
    if (y + rows() > 192)
        a->state = ALIEN_NONE;
}

static void alien_new(void)
{
    alien_t *a = aliens;
    uint8_t n, here = 0, most;

    if (door_open || clock_round < FIRST_TIME)
        return;
    most = (clock_round - FIRST_TIME) / NEXT_TIME + 1;
    if (most > ALIENS)
        most = ALIENS;
    for (n = 0; n != ALIENS; ++n)
        here += aliens[n].state != ALIEN_NONE;
    if (here >= most)
        return;
    while (a->state)
        ++a;
    door = door == DOOR_LEFT ? DOOR_RIGHT : DOOR_LEFT;
    door_open = 1;
    a->state = ALIEN_COMES;
    a->x = door * 8 + 6;
    a->y = -14;
    a->frame = 0;
    a->direction = 0;
    a->time = 0;
}

void aliens_go(void)
{
    alien_t *a = aliens;
    uint8_t n, turn = 0;

    ++clock_round;
    if (!--frame_time) {
        frame_time = TURN_TIME;
        turn = 1;
    }
    for (n = ALIENS; n; --n, ++a) {
        if (!a->state)
            continue;
        a->frame += turn;
        switch (a->state) {
        case ALIEN_BURSTS:
            if (a->frame == BURST_FRAMES) {
                a->state = ALIEN_NONE;
                points(0x10);
            }
            continue;
        case ALIEN_COMES:
            if (++a->y == AREA_TOP) {
                a->state = ALIEN_FLIES;
                door_open = 0;
            }
            break;
        default:
            fly(a);
        }
        if (a->frame == level[L_FRAMES] >> 1)
            a->frame = 0;
    }
    /* the bat, 8 pixels high, and the shot */
    aliens_touch(bat_x, BAT_Y, BAT_W + bat_wide * 4, 8);
    if (shot.on && (aliens_touch(shot.x, shot.y, 3, 8) || aliens_touch(shot.x + BEAM_2, shot.y, 3, 8)))
        shot.on = 0;
    alien_new();
}
