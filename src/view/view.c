/* The screen: Layer 2, 256 x 192.
 *
 * The play area is made of cells of 8 x 8, as the original's is: a cell is half
 * a block, or ground, in the light or in shadow. The blocks of the rules say which,
 * so a block that goes needs only the cells around it again.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "palette/palette.h"
#define GROUND_COLOURS
#include "view/view.h"

BANK_TABLE(uint8_t, ground);
BANK_TABLE(uint8_t, stone);

static uint8_t to_bank;                     /* 16K bank of the screen to draw on */
static uint8_t shown_bank = L2_A;

BANK_ARRAY(uint8_t, palettes, 2 * 512);     /* play, title */
static uint8_t blocks_room[3][128];         /* plain, silver, gold: two halves of 8 x 8 */
static uint8_t (*blocks)[128] = blocks_room;

/* What a step of the light changes on a block, for silver and for gold, the two
 * kinds that it runs over: the place from the top left pixel of the block, x and
 * then y, and the new colour. */
#define TURNS 46
typedef struct { uint8_t x, y, colour; } turn_t;
static turn_t turns_room[16][TURNS];
static turn_t (*turns)[TURNS] = turns_room;
BANK_ARRAY(uint8_t, turns_n, 8);

static uint8_t pattern;                     /* of the ground, 0 to 4 */

/* What Layer 2 shows. */
BANK_ARRAY(uint8_t, lit, BLOCKS);
static uint8_t lit_any, shown_lives, shown_door, shown_exit, shown_mouth, shown_colour;
BANK_ARRAY(uint8_t, shown_digits, 12);

/* ---- the tools ---- */

static uint8_t *pixel_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU2((to_bank << 1) + (y >> 5));
    return SP_PTR(WIN_TO) + ((uint16_t)(y & 31) << 8 | x);
}

static void screen_hidden(void) { to_bank = L2_A + L2_B - shown_bank; }

static void screen_show(void)
{
    shown_bank = to_bank;
    tick_wait();
    ZXN_WRITE_REG(REG_LAYER_2_RAM_PAGE, to_bank);
}

static void colours_write(uint8_t first, const uint8_t *p, uint16_t count)
{
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, first);
    for (; count; --count) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
    }
}

static void box_fill(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour)
{
    uint8_t *p;
    uint8_t n;

    for (; h; --h, ++y) {
        p = pixel_at(x, y);
        n = (uint8_t)w;
        do
            *p++ = colour;
        while (--n);
    }
}

static void screen_clear(void)
{
    screen_hidden();
    box_fill(0, 0, 256, 192, 0);
}

/* A letter in a ramp of six colours, with the colour `back` one pixel down and
 * right of it. 0xE3 is no colour. */
static void letter_draw(uint8_t x, uint8_t y, uint8_t glyph, uint8_t ramp, uint8_t back)
{
    pic_t pic;
    const uint8_t *from;
    uint8_t *to;
    uint8_t r, c, v;

    if (glyph == ' ')
        return;
    if (glyph >= 10)
        glyph -= 0x34;
    pic_get(PIC_FONT_LETTERS, &pic);
    from = SP_PTR(WIN_FROM) + pic.off + (uint16_t)glyph * 64;
    if (back != PIC_TRANSPARENT)
        for (r = 0; r != 8; ++r, from += 8) {
            to = pixel_at(x + 1, y + r + 1);
            ZXN_WRITE_MMU3(pic.page);
            for (c = 0; c != 8; ++c, ++to)
                if (from[c] != PIC_TRANSPARENT)
                    *to = back;
        }
    from = SP_PTR(WIN_FROM) + pic.off + (uint16_t)glyph * 64;
    ramp -= RAMP_STEEL;
    for (r = 8; r; --r, ++y) {
        to = pixel_at(x, y);
        ZXN_WRITE_MMU3(pic.page);
        for (c = 8; c; --c, ++to) {
            v = *from++;
            if (v != PIC_TRANSPARENT)
                *to = v + ramp;
        }
    }
}

/* Draws `rows` rows and `columns` columns of a picture, from its row `first`.
 * Where it shows what is behind it, `clear` is the colour. 0xE3: nothing. */
static void part_draw(uint16_t n, uint8_t x, uint8_t y, uint8_t first, uint8_t rows, uint8_t columns, uint8_t clear)
{
    pic_t pic;
    const uint8_t *from, *p;
    uint8_t *to;
    uint8_t c, v;

    pic_get(n, &pic);
    from = SP_PTR(WIN_FROM) + pic.off + first * pic.w;
    if (!columns)
        columns = (uint8_t)pic.w;
    if (!rows)
        rows = (uint8_t)pic.h;
    for (; rows; --rows, ++y, from += pic.w) {
        to = pixel_at(x, y);
        ZXN_WRITE_MMU3(pic.page);
        for (p = from, c = columns; c; --c, ++to) {
            v = *p++;
            if (v == PIC_TRANSPARENT)
                v = clear;
            if (v != PIC_TRANSPARENT)
                *to = v;
        }
    }
}

static void pic_draw(uint16_t n, uint8_t x, uint8_t y) { part_draw(n, x, y, 0, 0, 0, PIC_TRANSPARENT); }

/* ---- the play area ---- */

/* What is at a cell: a block of grid, 0 for ground, or BORDER */
#define BORDER 0xFF

static uint8_t cell_what(uint8_t cx, uint8_t cy)
{
    if (!cx || !cy || cx >= 23)
        return BORDER;
    if (cy < BLOCKS_TOP / 8 || cy >= BLOCKS_TOP / 8 + ROWS)
        return 0;
    return grid[(cy - BLOCKS_TOP / 8) * COLUMNS + ((cx - 1) >> 1)];
}

/* Ground is dark when a block or the border is up and left of it. */
static void cell_draw(uint8_t cx, uint8_t cy)
{
    uint8_t *to = pixel_at(cx << 3, cy << 3);
    const uint8_t *from;
    uint8_t r, c, v, add, k = cell_what(cx, cy);

    ZXN_WRITE_MMU3(PAGE_GROUND);
    from = SP_PTR(WIN_FROM) + ((uint16_t)pattern << 10) + ((uint16_t)(cy & 3) << 8) + ((cx & 3) << 3);
    add = RAMP_GROUND;
    if (!doh && (k || cell_what(cx - 1, cy - 1)))
        add += 8;
    for (r = 8; r; --r, to += 248, from += 24)
        for (c = 8; c; --c)
            *to++ = *from++ + add;
    if (!k)
        return;
    from = blocks[k < SILVER ? 0 : k - SILVER + 1] + (cx & 1 ? 0 : 64);
    add = k < SILVER ? (k - 1) << 3 : 0;
    to = pixel_at(cx << 3, cy << 3);
    for (r = 8; r; --r, to += 248)
        for (c = 8; c; --c, ++to) {
            v = *from++;
            if (v != PIC_TRANSPARENT)
                *to = v + add;
        }
}

static void block_draw(uint8_t cell)
{
    uint8_t cy = BLOCKS_TOP / 8 + cell / COLUMNS, cx = 1 + (cell % COLUMNS << 1);

    cell_draw(cx, cy);
    cell_draw(cx + 1, cy);
}

static const turn_t *turn_from;
static uint8_t *turn_to;
static uint8_t turn_n;

/* Puts turn_n pixels of turn_from on the block at turn_to. A block is inside 256
 * bytes of a row, so x needs no carry. */
static void turns_put(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    push ix
    ld hl,(_turn_to)
    ld c,l
    ld a,h
    ld ixh,a
    ld a,(_turn_n)
    ld b,a
    ld hl,(_turn_from)
turns_loop:
    ld a,(hl)
    inc hl
    add a,c
    ld e,a
    ld a,(hl)
    inc hl
    add a,ixh
    ld d,a
    ld a,(hl)
    inc hl
    ld (de),a
    djnz turns_loop
    pop ix
    ret
__endasm;
}
/* The same in C:
static void turns_put(void)
{
    const turn_t *t = turn_from;

    do {
        turn_to[(uint16_t)t->y << 8 | t->x] = t->colour;
        ++t;
    } while (--turn_n);
}
 */

static void block_light(uint8_t cell, uint8_t step)
{
    turn_n = turns_n[step];
    if (grid[cell] == GOLD)
        step += 8;
    turn_from = turns[step];
    turn_to = pixel_at(AREA_LEFT + (cell % COLUMNS << 4), BLOCKS_TOP + (cell / COLUMNS << 3));
    turns_put();
}

/* The original has a picture for each step, which changes what the steps before it
 * left: a pixel gets white, or its colour again. */
static void lights_start(void)
{
    uint8_t n, r, c, from;
    uint16_t bits, left, was[7];
    turn_t *silver, *gold;

    for (r = 0; r != 7; ++r)
        was[r] = 0;
    for (n = 0; n != 8; ++n) {
        silver = turns[n];
        gold = turns[n + 8];
        turns_n[n] = 0;
        for (r = 0; r != 7; ++r) {
            bits = (uint16_t)orig8(O_LIGHT + n * 16 + r * 2) << 8;
            bits |= orig8(O_LIGHT + 1 + n * 16 + r * 2);
            left = was[r];
            was[r] = left ^ bits;
            for (c = 0; c != 16; ++c, bits <<= 1, left <<= 1) {
                from = ((r + 1) << 3) + (c & 7) + ((c & 8) << 3);
                if (!(bits & 0x8000) || blocks[1][from] == PIC_TRANSPARENT)
                    continue;
                silver->x = gold->x = c;
                silver->y = gold->y = r + 1;
                silver->colour = left & 0x8000 ? blocks[1][from] : RAMP_METAL + 6;
                gold->colour = left & 0x8000 ? blocks[2][from] : RAMP_METAL + 6;
                ++silver;
                ++gold;
                ++turns_n[n];
            }
        }
    }
}

/* The cells of a block that went, and those that were in its shadow. */
static void block_gone(uint8_t cell)
{
    uint8_t cy = BLOCKS_TOP / 8 + cell / COLUMNS, cx = 1 + (cell % COLUMNS << 1);

    block_draw(cell);
    cell_draw(cx + 1, cy + 1);
    if (cx + 2 != 23)
        cell_draw(cx + 2, cy + 1);
    lit[cell] = 0;
}

/* A piece of the border by its letter in the original, 'a' to 'm' */
static void piece_draw(uint8_t cx, uint8_t cy, uint8_t letter)
{
    part_draw(PIC_BORDER_PIECES, cx << 3, cy << 3, (letter - 'a') << 3, 8, 0, 0);
}

static void border_draw(void)
{
    uint8_t n;

    for (n = 0; n != 24; ++n)
        piece_draw(n, 0, orig8(O_BORDER_TOP + n));
    for (n = 0; n != 23; ++n) {
        piece_draw(0, n + 1, orig8(O_BORDER_SIDE + n));
        piece_draw(23, n + 1, orig8(O_BORDER_SIDE + n));
    }
    shown_door = 0;
    shown_exit = 0;
}

static void door_draw(void)
{
    uint8_t n;

    if (door_open)
        box_fill(door << 3, 0, 24, 8, 0);
    else
        for (n = 0; n != 24; ++n)
            piece_draw(n, 0, orig8(O_BORDER_TOP + n));
    shown_door = door_open;
}

static void digit_draw(uint8_t x, uint8_t y, uint8_t d) { part_draw(PIC_PANEL_DIGITS, x, y, d << 4, 16, 0, 0); }

static void number_draw(uint8_t y, const uint8_t *digits, uint8_t *old)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        if (old[n] != digits[n]) {
            old[n] = digits[n];
            digit_draw(200 + (n << 3), y, digits[n]);
        }
}

static const uint8_t life_x_room[4] = { 200, 224, 200, 224 };
static const uint8_t life_y_room[4] = { 104, 104, 120, 120 };
BANK_TABLE(uint8_t, life_x);
BANK_TABLE(uint8_t, life_y);

static void lives_draw(void)
{
    uint8_t n;

    for (n = 0; n != 4; ++n)
        if (n + 1 < lives)
            part_draw(PIC_BAT_NORMAL, life_x[n], life_y[n], 0, 8, 24, 0);
        else
            box_fill(life_x[n], life_y[n], 24, 8, 0);
    shown_lives = lives;
}

static void panel_draw(void)
{
    uint8_t n;

    pic_draw(PIC_PANEL_SCORE, 200, 1);
    pic_draw(PIC_PANEL_HI, 200, 49);
    pic_draw(PIC_PANEL_ROUND, 200, 129);
    for (n = 0; n != 12; ++n)
        shown_digits[n] = 0xFF;
    number_draw(32, score, shown_digits);
    number_draw(80, best, shown_digits + 6);
    if (round_no >= 10)
        digit_draw(208, 160, round_no / 10);
    digit_draw(216, 160, round_no % 10);
    lives_draw();
}

/* ---- the last round ---- */

static void mouth_draw(void)
{
    uint8_t n = doh_mouth;

    if (n > 20)
        n = 40 - n;
    if (!(n & 3) || shown_mouth == n)
        return;
    shown_mouth = n;
    pic_draw(PIC_DOH_MOUTH1 + (n >> 2), 80, 82);
}

static void face_colour(void)
{
    uint8_t n = doh_glow;

    if (n == shown_colour)
        return;
    shown_colour = n;
    colours_write(RAMP_STONE, stone + n * 16, 8);
}

/* ---- called from main memory ---- */

void *view_start(void)
{
    uint8_t n;
    pic_t pic;
    const uint8_t *from;
    uint16_t i;

    /* The palettes come from the card once, by way of the palette that is not
     * shown. */
    load_palette(SET_PLAY, RPC_SELECT_LAYER_2_PALETTE_1);
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 0, palettes, 0);
    load_palette(SET_TITLE, RPC_SELECT_LAYER_2_PALETTE_1);
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 0, palettes + 512, 0);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    for (n = 0; n != 3; ++n) {
        pic_get(PIC_BLOCK_PLAIN + n, &pic);
        ZXN_WRITE_MMU3(pic.page);
        from = SP_PTR(WIN_FROM) + pic.off;
        for (i = 0; i != 128; ++i)
            blocks[n][i] = *from++;
    }
    lights_start();
    sprites_start();
    return 0;
}

void *view_palette(void)
{
    colours_write(0, palettes, 256);
    colours_write(RAMP_GROUND, ground + 32 * (doh ? GROUND_DARK : level[L_COLOUR] & 0x10 ? GROUND_RED : GROUND_BLUE), 16);
    return 0;
}

void *view_round(void)
{
    uint8_t n, x, y;

    sprites_hide();
    screen_clear();
    pattern = doh ? 4 : (round_no - 1) & 3;
    for (n = 0; n != BLOCKS; ++n)
        lit[n] = 0;
    border_draw();
    for (y = 1; y != 24; ++y)
        for (x = 1; x != 23; ++x)
            cell_draw(x, y);
    if (doh)
        pic_draw(PIC_DOH_FACE, 64, 40);
    shown_mouth = 0;
    shown_colour = 0;
    panel_draw();
    screen_show();
    view_palette();
    return 0;
}

void *view_bat(void)
{
    sprites_pass(1);
    sprites_make(256);
    tick_wait();
    return 0;
}

static void round_text(void)
{
    uint8_t x = 64, c, n;

    for (n = 0;; ++n) {
        c = orig8(O_TEXT_ROUND + n);
        if (c == 0xFF)
            break;
        letter_draw(x, 144, c, WHITE_RAMP, 0);
        x += 8;
    }
    if (round_no >= 10) {
        letter_draw(x, 144, round_no / 10, WHITE_RAMP, 0);
        x += 8;
    }
    letter_draw(x, 144, round_no % 10, WHITE_RAMP, 0);
}

void *view_life(void)
{
    border_draw();
    lives_draw();
    round_text();
    sprites_new();
    view_bat();
    return 0;
}

void *view_begin(void)
{
    uint8_t x;

    for (x = 8; x != 18; ++x) {
        cell_draw(x, 18);
        cell_draw(x, 19);
    }
    sprites_new();
    return 0;
}

void *view_pass(void)
{
    sprites_pass(0);
    return 0;
}

void *view_make(void *part)
{
    sprites_make((uint16_t)part);
    return 0;
}

void *view_draw(void)
{
    uint8_t n, v;
    const uint8_t *c;
    uint8_t *l;

    if (gone_n) {
        for (n = 0; n != gone_n; ++n)
            block_gone(gone[n]);
        gone_n = 0;
    }
    if (lights_on || lit_any) {
        lit_any = 0;
        c = light;
        l = lit;
        for (n = 0; n != BLOCKS; ++n, ++c, ++l) {
            v = *c;
            if (v)
                lit_any = 1;
            if (v == *l)
                continue;
            *l = v;
            if (v)
                block_light(n, v - 1);
            else
                block_draw(n);
        }
    }
    if (score_new) {
        score_new = 0;
        number_draw(32, score, shown_digits);
    }
    if (shown_lives != lives)
        lives_draw();
    if (shown_door != door_open)
        door_draw();
    if (power == POWER_DOOR) {
        n = (uint8_t)clock_life & 2 ? 2 : 1;
        if (n != shown_exit) {
            shown_exit = n;
            pic_draw(n == 2 ? PIC_DOOR_EXIT1 : PIC_DOOR_EXIT2, 184, 176);
        }
    }
    if (doh) {
        mouth_draw();
        face_colour();
    }
    return 0;
}

void *view_over(void)
{
    uint8_t n, c;

    sprites_hide();
    for (n = 0;; ++n) {
        c = orig8(O_TEXT_OVER + n);
        if (c == 0xFF)
            return 0;
        letter_draw(56 + (n << 3), 160, c, WHITE_RAMP, 0);
    }
}

/* Takes more and more pixels of the face away. */
void *view_dissolve(uint8_t n)
{
    uint8_t y, x, m, v;
    uint8_t *to;
    const uint8_t *from;

    for (y = 40; y != 120; ++y) {
        m = orig8(O_DISSOLVE + (n & 7) * 8 + (y & 7));
        to = pixel_at(64, y);
        ZXN_WRITE_MMU3(PAGE_GROUND);
        from = SP_PTR(WIN_FROM) + ((uint16_t)pattern << 10) + ((uint16_t)(y & 31) << 5);
        for (x = 0; x != 56; ++x, ++to) {
            v = 0x80 >> (x & 7);
            if (!(m & v))
                *to = from[x & 31] + RAMP_GROUND;
        }
    }
    return 0;
}

/* ---- for bank menu ---- */

void *title_screen(void)
{
    sprites_hide();
    screen_clear();
    pic_draw(PIC_TITLE_LOGO_TOP, 48, 0);
    pic_draw(PIC_TITLE_LOGO_BOTTOM, 48, 32);
    return 0;
}

/* The original makes its stars from 40 words of its own code. */
void *story_screen(void)
{
    uint8_t n, bit = 1, h, l, x;
    uint16_t a = 0x9000;

    sprites_hide();
    screen_clear();
    for (n = 40; n; --n) {
        do {
            l = orig8(a);
            h = orig8(a + 1) & 0x1F;
            a += 2;
        } while (h >= 0x18);
        for (x = 0; !(bit << x & 0x80); ++x)
            ;
        x += l << 3;
        l = (l >> 2 & 0x38) | (h & 7) | (h << 3 & 0xC0);
        *pixel_at(x, l) = RAMP_METAL + 2 + (n & 3) + (n & 1);
        bit = bit & 1 ? 0x80 : bit >> 1;
    }
    pic_draw(PIC_TITLE_SHIP_TOP, 48, 96);
    pic_draw(PIC_TITLE_SHIP_BOTTOM, 48, 140);
    return 0;
}

void *screen_new_show(void)
{
    screen_show();
    colours_write(0, palettes + 512, 256);
    return 0;
}

void *letter_put(void)
{
    box_fill(letter.x, letter.y, 8, 8, 0);
    letter_draw(letter.x, letter.y, letter.glyph, letter.ramp, letter.back);
    return 0;
}

void *box_clear(void)
{
    box_fill(0, box_y, 256, box_h, 0);
    return 0;
}
