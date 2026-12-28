/* Main memory: the interrupt, the sound, the keys, and what the rules need. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "copper/copper.h"
#include "sprite/sprite.h"
#include "input/input.h"
#include "game/game.h"

volatile uint8_t ticks;
uint8_t hz60;
uint8_t sprite_bytes[SPRITES_MAX * 4];
volatile uint8_t sprite_n, sprites_ready;
letter_t letter;
uint8_t box_y, box_h;

static uint8_t vectors[64];

/* ---- the original's bytes ---- */

const uint8_t *orig_at(uint16_t a)
{
    a -= ORIG_FIRST;
    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(a >> 13));
    return SP_PTR(WIN_FROM + (a & 0x1FFF));
}

uint8_t orig8(uint16_t a) { return *orig_at(a); }

/* The original takes its chance from the refresh register too. */
uint8_t refresh;
uint8_t chance(void)
{
__asm
    ld a,r
    ld (_refresh),a
__endasm;
    return refresh;
}

/* ---- keys ---- */

uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

uint8_t any_key(void) { return row_read(0x00); }

/* Left: 1, or CAPS SHIFT to V. Right: 2, or SPACE to B. Fire: 5, or the rows of
 * A and ENTER. A Kempston joystick is always on. */
uint8_t keys_read(void)
{
    uint8_t k = sp_joy1_read() & 0x1F, n = row_read(0xF7);

    if (n & 0x01 || row_read(0xFE))
        k |= KEY_LEFT;
    if (n & 0x02 || row_read(0x7F))
        k |= KEY_RIGHT;
    if (n & 0x10 || row_read(0xBD))
        k |= KEY_FIRE;
    return k;
}

/* ---- sound ----
 *
 * The original switches its speaker on and off. Here that gives a level for each
 * video line, and the copper writes one to the DAC at each line. wave is a ring:
 * wave_put writes at wave_in, the interrupt reads at wave_out.
 */
#define LINES      312                  /* of a frame of the original, and of the copper's list */
#define SHOWN      192                  /* of these are the picture */
#define REST       0x40
#define LOUD       0x28
#define WAVE       1024

uint8_t wave[WAVE];
volatile uint16_t wave_in, wave_out;
static uint16_t frame_lines;
static uint8_t quiet;

static void wave_put(uint8_t v)
{
    wave[wave_in] = v;
    wave_in = (wave_in + 1) & (WAVE - 1);
}

/* n times the same level */
static void wave_run(uint8_t n, uint8_t v)
{
    uint8_t *p = wave + wave_in;
    uint16_t to = wave_in + n;

    if (!n)
        return;
    if (to < WAVE) {
        do
            *p++ = v;
        while (--n);
        wave_in = to;
        return;
    }
    do
        wave_put(v);
    while (--n);
}

static uint16_t wave_free(void) { return (wave_out - wave_in - 1) & (WAVE - 1); }

/* The original changes the speaker while the beam is in the picture, and leaves it
 * as it is in the border. A period of 1 is 246 T-states, and a video line 224, so
 * the places of the changes are in 1/256 of a line. */
#define PERIOD     281

void sound_frame(uint8_t period)
{
    static uint8_t level;
    uint8_t line = 0, next, part;
    uint16_t edge = 0, half = (uint16_t)period * PERIOD;

    if (!period || wave_free() < LINES) {
        level = 0;
        return;
    }
    while (period < SHOWN) {
        edge += half;
        next = edge >> 8;
        if (next >= SHOWN || edge < half)
            break;
        if (next != line)
            wave_run(next - line, REST + level);
        /* The line with the change has a part of both levels. */
        part = (uint8_t)((uint16_t)LOUD * (uint8_t)edge >> 8);
        wave_put(REST + (level ? part : LOUD - part));
        level ^= LOUD;
        line = next + 1;
    }
    wave_run(SHOWN - line, REST + level);
    wave_run(LINES - SHOWN, REST + level);
}

void frames_sound(uint8_t n)
{
    for (; n; --n) {
        sound_frame((uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)sound_next, SP_BANK16(BANK_RULES)));
        frames_wait(1);
    }
}

/* ---- the tunes ----
 *
 * The original stops for a tune, and so does this. A tune has two rows of notes, a
 * table of periods, and a time for all its notes. The two voices share the speaker:
 * in each loop of 96 T-states at 3.5 MHz it follows the first for 53 and the second
 * for 43, and a voice changes after `period` loops. This loop runs at 7 MHz, so it
 * has 192 T-states, 106 and 86.
 */
typedef struct { uint16_t a, b, periods; uint8_t time; } tune_t;
static const tune_t tunes[4] = {
    { 0xF10A, 0xF119, 0xF0D4, 0xEB },
    { 0xF233, 0xF265, 0xF1FD, 0xED },
    { 0xF3A0, 0xF3B1, 0xF36A, 0xEF },
    { 0xF4CB, 0xF54D, 0xF495, 0xE9 },
};
#define TUNE_END   0x40
#define NO_NOTE    1            /* as a period */
#define SPEAKER    0x10

static uint8_t note_a, note_b;          /* the periods */
static uint8_t note_on_a, note_on_b;    /* SPEAKER, or 0 for a voice that rests */
static uint8_t note_time;               /* in 256 loops */

/* Plays a note. The speed of the CPU is 7 MHz, and interrupts are off. */
static void note_play(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    push ix
    ld a,(_note_on_a)
    ld (note_turn_a + 1),a
    ld a,(_note_on_b)
    ld (note_turn_b + 1),a
    ld a,(_note_a)
    ld h,a
    ld a,(_note_b)
    ld l,a
    ld a,(_note_time)
    ld ixh,a
    ld ixl,0
    ld bc,0                     ; the levels of the two voices
    ld de,0x0101                ; loops to their next change
note_loop:
    ld a,b
    out (0xFE),a                ; the first voice
    dec d
    jr nz,note_same_a           ; 12 + 7 + 12, or 7 + 19 + 5
    ld d,h
    ld a,b
note_turn_a:
    xor a,0x10
    ld b,a
    ret c
note_a_done:
    ex (sp),hl                  ; 56 T-states
    ex (sp),hl
    ld a,(hl)
    ld a,(hl)
    nop
    ld a,c
    out (0xFE),a                ; the second voice
    dec e
    jr nz,note_same_b
    ld e,l
    ld a,c
note_turn_b:
    xor a,0x10
    ld c,a
    ret c
note_b_done:
    ld a,(hl)                   ; 18 T-states
    ld a,(hl)
    nop
    dec ixl
    jp nz,note_loop
    dec ixh
    jp nz,note_loop
    xor a,a
    out (0xFE),a
    pop ix
    ret
note_same_a:
    ld a,(hl)
    jr note_a_done
note_same_b:
    ld a,(hl)
    jr note_b_done
__endasm;
}
/* The same in C, without its times:
static void note_play(void)
{
    uint8_t a = 0, b = 0, to_a = 1, to_b = 1;
    uint16_t n = (uint16_t)note_time << 8;

    for (; n; --n) {
        z80_outp(0xFE, a);
        if (!--to_a) {
            to_a = note_a;
            a ^= note_on_a;
        }
        z80_outp(0xFE, b);
        if (!--to_b) {
            to_b = note_b;
            b ^= note_on_b;
        }
    }
    z80_outp(0xFE, 0);
}
 */

uint8_t tune_play(uint8_t tune, sp_far16_fn_t each, uint8_t bank)
{
    const tune_t *t = &tunes[tune];
    uint16_t a = t->a, b = t->b;
    uint8_t p, q, r;

    for (;; ++a, ++b) {
        p = orig8(a);
        q = orig8(b);
        if (p == TUNE_END || q == TUNE_END)
            return 0;
        note_a = orig8(t->periods + (uint8_t)(p + 12));
        note_b = orig8(t->periods + (uint8_t)(q + 12));
        note_on_a = note_a == NO_NOTE ? 0 : SPEAKER;
        note_on_b = note_b == NO_NOTE ? 0 : SPEAKER;
        /* A rest of both is a little shorter. */
        note_time = note_on_a | note_on_b ? 0 - t->time : ~t->time;
        intrinsic_di();
        ZXN_NEXTREG(REG_TURBO_MODE, 0x01);
        note_play();
        ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
        intrinsic_ei();
        if (each) {
            r = (uint8_t)(uint16_t)sp_far16(each, bank);
            if (r)
                return r;
        }
    }
}

/* Writes n samples from `from` to the copper's list, from the low byte of the
 * address in its memory. A sample is the low byte of a MOVE, 4 bytes from the
 * next one. When send_still is not 0, all of them are the first. */
static const uint8_t *send_from;
static uint8_t send_n, send_at, send_still;
static const uint8_t rest = REST;

static void samples_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_still)
    or a,a
    ld a,0x23                   ; inc hl
    jr z,samples_step
    xor a,a                     ; nop
samples_step:
    ld (samples_inc),a
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_at)
    ld c,a
samples_loop:
    ld a,c
    nextreg 0x61,a
    add a,4
    ld c,a
    ld a,(hl)
samples_inc:
    inc hl
    nextreg 0x60,a
    djnz samples_loop
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    const uint8_t *p = send_from;
    uint8_t n = send_n, at = send_at;

    do {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *p);
        at += 4;
        if (!send_still)
            ++p;
    } while (--n);
}
 */

/* A frame of samples, from the line that the beam comes to next. */
static void wave_frame(void)
{
    uint16_t have = (wave_in - wave_out) & (WAVE - 1), todo = frame_lines, line, n;

    if (!have) {
        if (quiet)
            return;
        quiet = 1;
    } else
        quiet = 0;
    line = ((uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) + 3;
    if (line >= frame_lines)
        line -= frame_lines;
    while (todo) {
        n = 64 - (line & 63);           /* to the end of 256 bytes */
        if (n > frame_lines - line)
            n = frame_lines - line;
        if (n > todo)
            n = todo;
        if (have) {
            if (n > have)
                n = have;
            if (n > WAVE - wave_out)
                n = WAVE - wave_out;
            send_still = 0;
            send_from = wave + wave_out;
            wave_out = (wave_out + n) & (WAVE - 1);
            have -= n;
        } else {
            send_still = 1;
            send_from = &rest;
        }
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(line >> 6));
        send_at = (uint8_t)(line << 2) + 3;
        send_n = (uint8_t)n;
        samples_send();
        todo -= n;
        line += n;
        if (line == frame_lines)
            line = 0;
    }
}

/* ---- the frame interrupt ---- */

static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld a,(_sprite_n)
    add a,a
    add a,a
    ret z
    ld hl,_sprite_bytes
    ld b,a
    ld c,0x57
    otir
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint8_t n = sprite_n * 4;
    const uint8_t *p = sprite_bytes;

    IO_SPRITE_SLOT = 0;
    for (; n; --n)
        IO_SPRITE_ATTRIBUTE = *p++;
}
 */

static void frame(void)
{
    if (sprites_ready) {
        sprites_send();
        sprites_ready = 0;
    }
    wave_frame();
    ++ticks;
}

void tick_wait(void)
{
    uint8_t t = ticks;

    while (t == ticks)
        intrinsic_halt();
}

void frames_wait(uint8_t n)
{
    uint8_t sixth = 5;

    for (; n; --n) {
        tick_wait();
        if (hz60 && !--sixth) {
            sixth = 5;
            tick_wait();
        }
    }
}

void sprites_hide(void)
{
    uint8_t n;

    for (n = 0; n != SPRITES_MAX * 4; ++n)
        sprite_bytes[n] = 0;
    sprite_n = SPRITES_MAX;
    sprites_ready = 1;
    tick_wait();
}

/* A line of the copper's list: wait, then write the DAC. */
static uint16_t line_code[2];

void sys_start(void)
{
    uint16_t n;
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    frame_lines = hz60 ? 262 : LINES;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs on */
    sp_copper_mode(SP_COPPER_STOP);
    line_code[1] = SP_COPPER_MOVE(0x2D, REST);
    for (n = 0; n != LINES; ++n) {
        line_code[0] = SP_COPPER_WAIT(n, 0);
        sp_copper_load(n * 2, line_code, 2);
    }
    line_code[0] = SP_COPPER_HALT;
    sp_copper_load(LINES * 2, line_code, 1);
    sp_copper_mode(SP_COPPER_FRAME);
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 255, 0, 191);
    /* The sprite with the lowest number is on top. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    sp_irq_im2_on(table, frame);
}
