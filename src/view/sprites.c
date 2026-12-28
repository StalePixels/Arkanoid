/* The things that move, on hardware sprites.
 *
 * At the start each picture is cut in tiles of 16 x 16, in pages of their own.
 * Pattern memory is a cache of the tiles: 64 of them, more than a picture of
 * the game needs. A tile that is not there goes in a place that neither this
 * picture nor the one before uses, so it can be written at any time.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "view/view.h"

#define PATTERNS 64
#define NONE     0xFF

typedef struct { uint8_t tile, columns, rows; } shape_t;
#define SHAPES   128
BANK_ARRAY(shape_t, shapes, SHAPES);        /* by the number of the picture */

BANK_ARRAY(uint8_t, place, TILES_MAX);      /* of a tile in pattern memory */
BANK_ARRAY(uint8_t, empty, TILES_MAX);      /* wholly transparent */
BANK_ARRAY(uint8_t, tile_at, PATTERNS);
BANK_ARRAY(uint8_t, used, PATTERNS);
static uint8_t now_n = 2, hand, tiles_n;

/* The pictures of the frames of the aliens, by the low byte of their table. */
#define FRAMES_MAX 16
#define BURST      5
BANK_ARRAY(uint8_t, alien_pics, 6 * FRAMES_MAX);
static const uint16_t alien_table_room[6] = { 0x7656, 0x7746, 0x7696, 0x76C6, 0x77AE, O_BURST - LEVELS_MOVED };
BANK_TABLE(uint16_t, alien_table);
static const uint8_t alien_frames_room[6] = { 8, 13, 6, 16, 9, 7 };
BANK_TABLE(uint8_t, alien_frames);

static const uint8_t bat_pics_room[7] = { PIC_BAT_NORMAL, PIC_BAT_LASER, PIC_BAT_BURST1, PIC_BAT_BURST2, PIC_BAT_BURST3,
                                          PIC_BAT_BURST4, PIC_BAT_BURST5 };
BANK_TABLE(uint8_t, bat_pics);

/* The things: what is on top comes first. */
#define TH_BALLS    0
#define TH_BAT      3
#define TH_SHOT     4
#define TH_CAPSULE  5
#define TH_ALIENS   6
#define THINGS      9
typedef struct { uint8_t pic, kind, x, y, was_kind, was_x, was_y, moved; } thing_t;
BANK_ARRAY(thing_t, things, THINGS);

static void tile_cut(const pic_t *pic, uint8_t tx, uint8_t h)
{
    uint8_t *to = SP_PTR(WIN_TO) + ((uint16_t)(tiles_n & 31) << 8);
    const uint8_t *from;
    uint8_t r, c, x, v, any = 0;

    ZXN_WRITE_MMU2(PAGE_TILES + (tiles_n >> 5));
    ZXN_WRITE_MMU3(pic->page);
    for (r = 0; r != 16; ++r) {
        from = SP_PTR(WIN_FROM) + pic->off + r * pic->w + tx;
        x = tx;
        for (c = 0; c != 16; ++c, ++x) {
            v = r < h && x < (uint8_t)pic->w ? *from++ : PIC_TRANSPARENT;
            if (v != PIC_TRANSPARENT)
                any = 1;
            *to++ = v;
        }
    }
    empty[tiles_n++] = !any;
}

static void shape_cut(uint8_t n)
{
    pic_t pic;
    shape_t *s = &shapes[n];
    uint8_t c;

    pic_get(n, &pic);
    s->tile = tiles_n;
    s->columns = (uint8_t)(pic.w + 15) >> 4;
    s->rows = 1;
    for (c = 0; c != s->columns; ++c)
        tile_cut(&pic, c << 4, (uint8_t)pic.h);
}

void sprites_start(void)
{
    uint8_t k, f, n;
    uint16_t src, at;
    pic_t pic;

    for (n = 0; n != 7; ++n)
        shape_cut(bat_pics[n]);
    for (n = PIC_BAT_WIDE1; n != PIC_BAT_WIDE4 + 1; ++n)
        shape_cut(n);
    for (n = PIC_CAPSULE_SLOW0; n != PIC_CAPSULE_LIFE3 + 1; ++n)
        shape_cut(n);
    shape_cut(PIC_BALL_BALL);
    shape_cut(PIC_SHOT_SHOT);
    for (n = PIC_ALIENS_CONE_0_0; n != PIC_ALIENS_BURST_0_6 + 1; ++n)
        shape_cut(n);
    for (k = 0; k != 6; ++k) {
        at = alien_table[k] + LEVELS_MOVED;
        for (f = 0; f != alien_frames[k]; ++f, at += 2) {
            src = orig16(at) - ORIG_FIRST;
            for (n = PIC_ALIENS_CONE_0_0; n != PIC_ALIENS_BURST_0_6; ++n) {
                pic_get(n, &pic);
                if (pic.src == src)
                    break;
            }
            alien_pics[k * FRAMES_MAX + f] = n;
        }
    }
    for (k = 0; k != TILES_MAX; ++k)
        place[k] = NONE;
    for (k = 0; k != PATTERNS; ++k)
        tile_at[k] = NONE;
}

static uint8_t pattern_of(uint8_t tile)
{
    uint8_t p = place[tile];

    if (p == NONE) {
        do
            hand = (hand + 1) & (PATTERNS - 1);
        while (tile_at[hand] != NONE && (used[hand] == now_n || used[hand] == (uint8_t)(now_n - 1)));
        p = hand;
        if (tile_at[p] != NONE)
            place[tile_at[p]] = NONE;
        tile_at[p] = tile;
        place[tile] = p;
        ZXN_WRITE_MMU3(PAGE_TILES + (tile >> 5));
        /* The interrupt selects a sprite, and that moves the place to write. */
        while (sprites_ready)
            ;
        sp_spr_8bpp_pattern_upload(p, 1, SP_PTR(WIN_FROM) + ((uint16_t)(tile & 31) << 8));
    }
    used[p] = now_n;
    return p;
}

void sprites_new(void)
{
    uint8_t n;

    for (n = 0; n != THINGS; ++n)
        things[n].kind = 0;
}

static void thing_set(uint8_t n, uint8_t kind, uint8_t pic, uint8_t x, uint8_t y)
{
    thing_t *t = &things[n];

    t->kind = kind;
    t->pic = pic;
    t->x = x;
    t->y = y;
}

void sprites_pass(uint8_t bat_only)
{
    uint8_t n, k, d;
    const ball_t *b = balls;
    const alien_t *a = aliens;
    thing_t *t = things;

    for (n = 0; n != THINGS; ++n, ++t) {
        t->was_kind = t->kind;
        t->was_x = t->x;
        t->was_y = t->y;
        t->kind = 0;
    }
    if (bat_wide)
        thing_set(TH_BAT, 1, PIC_BAT_WIDE1 - 1 + bat_wide, bat_x + bat_wide * 2 - 8, 176);
    else
        thing_set(TH_BAT, 1, bat_pics[bat_look], bat_x, 176);
    if (!bat_only) {
        for (n = 0; n != BALLS; ++n, ++b)
            if (b->live)
                thing_set(TH_BALLS + n, 1, PIC_BALL_BALL, b->x >> 8, b->y >> 8);
        if (shot.on)
            thing_set(TH_SHOT, shot.x + 1, PIC_SHOT_SHOT, shot.x, shot.y);
        if (capsule.on)
            thing_set(TH_CAPSULE, capsule.kind + 1, PIC_CAPSULE_SLOW0 + capsule.kind * 4 + (capsule.y >> 2 & 3), capsule.x, capsule.y);
        for (n = 0; n != ALIENS; ++n, ++a)
            if (a->state) {
                k = BURST;
                if (a->state != ALIEN_BURSTS)
                    for (k = 0; k != 4; ++k)
                        if (level[L_ALIEN] == (uint8_t)alien_table[k])
                            break;
                thing_set(TH_ALIENS + n, k + 1, alien_pics[k * FRAMES_MAX + a->frame], (uint8_t)a->x, (uint8_t)a->y);
            }
    }
    for (n = 0, t = things; n != THINGS; ++n, ++t) {
        t->moved = 0;
        if (t->kind && t->kind == t->was_kind) {
            /* A thing that jumps is another thing in the same place. */
            d = t->x - t->was_x + 16;
            if (d <= 32) {
                d = t->y - t->was_y + 16;
                t->moved = d <= 32;
            }
        }
    }
}

static uint8_t between(uint8_t a, uint8_t b, uint8_t part)
{
    uint8_t d = b - a;

    if (d < 128)
        return a + (uint8_t)(((uint16_t)d * part + 128) >> 8);
    d = a - b;
    return a - (uint8_t)(((uint16_t)d * part + 128) >> 8);
}

void sprites_make(uint16_t part)
{
    const thing_t *t = things;
    const shape_t *s;
    uint8_t *to = sprite_bytes;
    uint8_t n, c, tile, x, y, count = 0;
    uint16_t tx;
    static uint8_t last;

    ++now_n;
    for (n = THINGS; n; --n, ++t) {
        if (!t->kind)
            continue;
        x = t->x;
        y = t->y;
        if (t->moved && part < 256) {
            x = between(t->was_x, x, (uint8_t)part);
            y = between(t->was_y, y, (uint8_t)part);
        }
        s = &shapes[t->pic];
        tile = s->tile;
        tx = (uint16_t)x + 32;
        /* An alien comes from above the screen: its y is then 0xF2 to 0xFF. */
        y += 32;
        for (c = s->columns; c; --c, ++tile, tx += 16)
            if (!empty[tile]) {
                *to++ = (uint8_t)tx;
                *to++ = y;
                *to++ = tx >> 8;
                *to++ = 0x80 | pattern_of(tile);
                ++count;
            }
    }
    n = count;
    while (count < last) {
        *to++ = 0;
        *to++ = 0;
        *to++ = 0;
        *to++ = 0;
        ++count;
    }
    last = n;
    sprite_n = count;
    sprites_ready = 1;
}
