/* The last round: a face that shoots. Its shots are in the places of the aliens. */
#include "rules/parts.h"

#define HITS          30
#define MOUTH_X       92
#define MOUTH_Y       82
#define AIM_X         88
#define SHOT_WAIT     15
#define SHOT_FRAMES   9
#define MOUTH_TIME    40

static uint8_t face_time;

void face_start(void)
{
    doh_hits = HITS;
    doh_mouth = 0;
    doh_glow = 0;
    face_time = 4;
}

uint8_t face_at(int16_t x, int16_t y)
{
    return x >= FACE_X && x < FACE_X + FACE_W && y >= FACE_Y && y < FACE_Y + FACE_H;
}

void face_hit(void)
{
    sound_at = S_DOH;
    doh_glow = 5;
    if (!--doh_hits)
        pass_end = PASS_WON;
}

/* Three shots, then the mouth moves. */
static void face_shoot(void)
{
    alien_t *a = aliens;
    uint8_t n;

    if (doh_mouth) {
        if (++doh_mouth == MOUTH_TIME) {
            doh_mouth = 0;
            doh_wait = 1;
        }
        return;
    }
    if (--doh_wait)
        return;
    for (n = ALIENS; n && a->state; --n)
        ++a;
    if (!n) {
        doh_mouth = 1;
        return;
    }
    doh_wait = SHOT_WAIT;
    a->state = ALIEN_SHOT;
    a->x = MOUTH_X;
    a->y = MOUTH_Y;
    a->frame = SHOT_FRAMES - 1;
    a->part = 0;
    a->side = (int16_t)(bat_x - AIM_X) * 9;
}

void face_go(void)
{
    alien_t *a = aliens;
    uint8_t n, turn = 0;

    face_shoot();
    if (!--face_time) {
        face_time = 4;
        turn = 1;
        if (doh_glow)
            --doh_glow;
    }
    for (n = ALIENS; n; --n, ++a) {
        if (a->state != ALIEN_SHOT)
            continue;
        a->y += 2;
        a->part += a->side;
        a->x += a->part >> 9;
        a->part &= 511;
        if (turn && ++a->frame == SHOT_FRAMES)
            a->frame = 0;
        if (a->y + 14 > BAT_Y && a->x + 11 > bat_x && a->x + 2 < bat_x + BAT_W + bat_wide * 4) {
            pass_end = PASS_LOST;
            return;
        }
        if (a->y > BAT_Y)
            a->state = ALIEN_NONE;
    }
}
