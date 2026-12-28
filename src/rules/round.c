/* A game, a round, a life and a pass. */
#include "rules/parts.h"

uint8_t pass_end;

/* Once, at the start of the program */
void *rules_start(void)
{
    angles_load();
    door = 15;
    doh_wait = 1;
    return 0;
}

void *things_clear(void)
{
    uint8_t n;

    for (n = 0; n != ALIENS; ++n)
        aliens[n].state = ALIEN_NONE;
    capsule.on = shot.on = 0;
    door_open = 0;
    return 0;
}

void *game_new(void)
{
    uint8_t n;

    lives = 5;
    for (n = 0; n != 6; ++n)
        score[n] = 0;
    return things_clear();
}

void *round_new(void)
{
    uint8_t n;
    uint16_t from;

    things_clear();
    ++round_no;
    from = O_LEVELS + (uint16_t)round_no * LEVEL_SIZE;
    for (n = 0; n != LEVEL_HEAD; ++n)
        level[n] = orig8(from + n);
    doh = round_no == ROUND_DOH;
    gone_n = 0;
    blocks_load();
    aliens_start();
    if (doh)
        face_start();
    return 0;
}

void *life_new(void)
{
    things_clear();
    bat_start();
    balls_start();
    keys = 0;
    sound_at = S_NONE;
    return 0;
}

/* A fiftieth of a second */
void *rules_pass(void)
{
    pass_end = PASS_ON;
    keys = keys_read();
    if (doh) {
        bat_move();
        balls_go();
        if (!pass_end)
            face_go();
        return (void *)pass_end;
    }
    lights_go();
    capsule_go();
    bat_move();
    if (pass_end)
        return (void *)pass_end;
    shot_go();
    if (!pass_end)
        balls_go();
    if (!pass_end)
        aliens_go();
    bat_width();
    return (void *)pass_end;
}

void *sound_next(void)
{
    uint8_t v = orig8(sound_at + 1);

    if (v)
        ++sound_at;
    return (void *)v;
}
