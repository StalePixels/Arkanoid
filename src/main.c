/* Start-up, then the game: the order of its scenes, and the time. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/game.h"

#define VIEW    SP_BANK16(BANK_VIEW)
#define RULES   SP_BANK16(BANK_RULES)
#define MENU    SP_BANK16(BANK_MENU)

/* The time since the last pass, in 1/256 of a frame of the original. A pass
 * takes one frame. */
#define PASS_TIME 256
#define LATE_MOST (3 * PASS_TIME)
uint16_t elapsed;
static uint8_t third, tick_last;

/* Adds the video frames that went by. When a picture takes too long there are two,
 * and the game stays on time. */
static void time_add(void)
{
    uint8_t n = ticks - tick_last;
    uint16_t t = elapsed;

    tick_last += n;
    for (; n && t < LATE_MOST; --n) {
        if (!hz60)
            t += 256;
        else {
            t += 213;
            if (++third == 3) {
                third = 0;
                ++t;
            }
        }
    }
    elapsed = t;
}

/* The next picture. The place of a thing goes from the last pass to this one as
 * the time goes. At 50 Hz, with a pass in each frame, that is the place of the
 * pass itself. */
static void picture(void)
{
    uint16_t part = elapsed + (hz60 ? 43 : 256);

    if (part > 256)
        part = 256;
    sp_far16_ptr(view_make, (void *)part, VIEW);
    tick_wait();
    sp_far16(view_draw, VIEW);
    time_add();
}

/* The passes, to one that ends them. */
static uint8_t passes(void)
{
    uint8_t r;

    elapsed = 0;
    tick_last = ticks;
    for (;;) {
        r = (uint8_t)(uint16_t)sp_far16(rules_pass, RULES);
        if (r)
            return r;
        sound_frame((uint8_t)(uint16_t)sp_far16(sound_next, RULES));
        sp_far16(view_pass, VIEW);
        if (elapsed >= PASS_TIME)               /* late: no picture of its own */
            sp_far16(view_draw, VIEW);
        while (elapsed < PASS_TIME)
            picture();
        elapsed -= PASS_TIME;
    }
}

/* The bat breaks up. */
static void lost(void)
{
    sp_far16(things_clear, RULES);
    sp_far16(view_draw, VIEW);
    bat_wide = 0;
    for (bat_look = 0; bat_look != 7; ++bat_look) {
        if (!(bat_look & 1))
            sound_at = S_LOST;
        sp_far16(view_bat, VIEW);
        frames_sound(5);
    }
    sprites_hide();
}

/* The bat goes out by the door. */
static void leave(void)
{
    uint8_t x;

    sp_far16(things_clear, RULES);
    for (x = 0xA0; x != 0xC1; ++x) {
        bat_x = x;
        if (!orig8(sound_at + 1))
            sound_at = S_LEAVE;
        sp_far16(view_bat, VIEW);
        frames_sound(2);
    }
    sp_far16(leave_points, RULES);
    sp_far16(view_draw, VIEW);
    frames_sound(20);
}

/* The last round is won. */
static void won(void)
{
    uint8_t n;

    sp_far16(things_clear, RULES);
    sprites_hide();
    for (n = 0; n != 16; ++n) {
        sound_at = S_DISSOLVE;
        sp_far16_u8(view_dissolve, n, VIEW);
        for (doh_glow = 5; doh_glow; --doh_glow) {
            sp_far16(view_draw, VIEW);
            frames_sound(1);
        }
        frames_sound(4);
    }
    sp_far16_ptr(story_run, (void *)1, MENU);
}

/* A game, to its end. round_no is the round before its first. */
static void game(void)
{
    uint8_t r;

    sp_far16(game_new, RULES);
    for (;;) {
        sp_far16(round_new, RULES);
        sp_far16(view_round, VIEW);
        for (;;) {
            sp_far16(life_new, RULES);
            sp_far16(view_life, VIEW);
            tune_play(TUNE_START, 0, 0);
            sp_far16(view_begin, VIEW);
            r = passes();
            if (r != PASS_LOST)
                break;
            lost();
            if (!--lives) {
                sp_far16(view_over, VIEW);
                tune_play(TUNE_OVER, 0, 0);
                return;
            }
        }
        if (r == PASS_DEMO) {
            score[0] = score[1] = 0;
            --round_no;
            return;
        }
        if (r == PASS_WON) {
            won();
            return;
        }
        if (r == PASS_LEAVE)
            leave();
        else {
            sp_far16(view_draw, VIEW);
            frames_sound(10);
        }
    }
}

int main(void)
{
    uint8_t r;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_GAME);
    sp_far16(view_start, VIEW);
    sp_far16(rules_start, RULES);
    sp_far16(menu_start, MENU);
    sys_start();
    for (;;) {
        r = (uint8_t)(uint16_t)sp_far16(title_run, MENU);
        demo = r == TITLE_DEMO;
        if (demo)
            round_no &= 31;
        else if (r == TITLE_AGAIN)
            --round_no;
        else {
            sp_far16_ptr(story_run, 0, MENU);
            round_no = 0;
        }
        game();
    }
}
