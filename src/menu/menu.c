/* The title with the high scores, and the story. Their texts are those of the
 * original. What moves here moves once for each note of the tune. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/game.h"
#include "game/colours.h"

#define O_SCORES      0xE976            /* lines of LINE bytes */
#define O_HEAD        0xE95C
#define O_STORY       0xE7C8
#define O_ENDING      0xE87B
#define O_BEST        0x9561
#define O_CHEAT       0x9570            /* a name of 6 letters, then a text */

/* A line: a name of 13 letters, the round, spaces, 0xFF, the 6 digits of the
 * score. The tens of the round are the last letter of the name. */
#define LINES         6
#define LINE          26
#define L_ROUND       13
#define L_SCORE       20
#define NAME          6

#define WHITE         (RAMP_METAL + 1)
#define VIEW          SP_BANK16(BANK_VIEW)
#define MENU          SP_BANK16(BANK_MENU)

BANK_ARRAY(uint8_t, table, LINES * LINE);

static uint8_t entry, cheat;            /* the line of the new score. LINES: none */
static uint8_t step, name_n, name_letter, name_held;
static uint16_t text;
static uint8_t text_x, text_y, text_wait;

static void put(uint8_t x, uint8_t y, uint8_t glyph, uint8_t ramp)
{
    letter.x = x;
    letter.y = y;
    letter.glyph = glyph;
    letter.ramp = ramp;
    letter.back = PIC_TRANSPARENT;
    sp_far16(letter_put, VIEW);
}

void *menu_start(void)
{
    uint8_t n;

    for (n = 0; n != LINES * LINE; ++n)
        table[n] = orig8(O_SCORES + n);
    for (n = 0; n != 6; ++n)
        best[n] = orig8(O_BEST + n);
    cheat = 0;
    return 0;
}

/* Puts the score in the table, when it is higher than one that is there. */
static void score_enter(void)
{
    uint8_t n, i;
    uint8_t *line, *to;

    for (entry = 0; entry != LINES; ++entry) {
        line = table + entry * LINE + L_SCORE;
        for (i = 0; i != 5 && score[i] == line[i]; ++i)
            ;
        if (i != 5 && score[i] > line[i])
            break;
    }
    if (entry == LINES)
        return;
    line = table + entry * LINE;
    to = table + LINES * LINE;
    for (n = (LINES - 1 - entry) * LINE; n; --n) {
        --to;
        *to = to[-LINE];
    }
    for (i = 0; i != L_ROUND; ++i)
        line[i] = ' ';
    if (round_no >= 10)
        line[L_ROUND - 1] = round_no / 10;
    line[L_ROUND] = round_no % 10;
    for (i = 0; i != 6; ++i)
        line[L_SCORE + i] = score[i];
}

static void table_draw(void)
{
    uint8_t n, i, c, y = 96;
    const uint8_t *line = table;

    for (i = 0;; ++i) {
        c = orig8(O_HEAD + i);
        if (c == 0xFF)
            break;
        put(24 + (i << 3), 80, c, WHITE);
    }
    for (n = 0; n != LINES; ++n, line += LINE, y += 16) {
        for (i = 0; i != L_SCORE - 1; ++i)
            put(24 + (i << 3), y, line[i], RAMP_STEEL);
        for (i = 0; i != 6; ++i) {
            c = line[L_SCORE + i];
            put(24 + ((L_SCORE - 1 + i) << 3), y, !i && !c ? ' ' : c, RAMP_STEEL);
        }
    }
}

/* ---- the name ---- */

static void name_done(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n)
        best[n] = table[L_SCORE + n];
    step = 1;
}

static void name_put(uint8_t v)
{
    put(24 + (name_n << 3), 96 + (entry << 4), v ? v + 0x40 : ' ', RAMP_RED);
}

/* Left and right change the letter, the rows of A and ENTER put it down, and
 * ENTER ends the name. */
static void name_note(void)
{
    uint8_t v;

    if (!row_read(0x3C)) {
        name_held = 0;
        return;
    }
    if (row_read(0xFE)) {
        name_letter = name_letter ? name_letter - 1 : 26;
        name_put(name_letter);
        return;
    }
    if (row_read(0x7F)) {
        name_letter = name_letter == 26 ? 0 : name_letter + 1;
        name_put(name_letter);
        return;
    }
    if (!row_read(0xBD))
        return;
    if (row_read(0xBF) & 1) {
        name_done();
        return;
    }
    if (name_held)
        return;
    name_held = 1;
    v = name_letter;
    name_put(v);
    table[entry * LINE + name_n] = v ? v + 0x40 : ' ';
    name_letter = 0;
    if (++name_n == NAME)
        name_done();
}

static void cheat_look(void)
{
    uint8_t n;

    if (entry == LINES)
        return;
    for (n = 0; n != NAME; ++n)
        if (table[entry * LINE + n] != orig8(O_CHEAT + n))
            return;
    cheat = 1;
}

/* After each note: the name, then no key, then any key starts. */
static void *title_note(void)
{
    if (!step)
        name_note();
    else if (step == 1) {
        if (!any_key())
            step = 2;
    } else if (any_key())
        return (void *)1;
    return 0;
}

/* The cheat: SPACE plays the last round again. Returns whether it was pressed. */
static uint8_t cheat_ask(void)
{
    uint8_t n, c;

    sp_far16(title_screen, VIEW);
    box_y = 0;
    box_h = 64;
    sp_far16(box_clear, VIEW);
    for (n = 0;; ++n) {
        c = orig8(O_CHEAT + NAME + n);
        if (c == 0xFF)
            break;
        put(72 + (n << 3), 88, c, WHITE);
    }
    sp_far16(screen_new_show, VIEW);
    n = 0;
    do {
        frames_wait(1);
        if (row_read(0x7F) & 1)
            return 1;
    } while (--n);
    return 0;
}

void *title_run(void)
{
    uint8_t r;

    score_enter();
    sp_far16(title_screen, VIEW);
    table_draw();
    sp_far16(screen_new_show, VIEW);
    step = entry == LINES;
    name_n = name_letter = name_held = 0;
    for (doh_wait = 4; doh_wait; --doh_wait) {
        r = tune_play(TUNE_TITLE, title_note, MENU);
        if (r) {
            cheat_look();
            if (cheat && (round_no - 1) & 31 && cheat_ask())
                return (void *)TITLE_AGAIN;
            return (void *)TITLE_GAME;
        }
    }
    cheat = 0;
    return (void *)TITLE_DEMO;
}

/* ---- the story ---- */

static void story_letter(uint8_t c)
{
    put(text_x, text_y, c, WHITE);
    text_x += 8;
}

/* Two letters for each note. 0 ends a line. After that, another 0 starts the
 * next one, 0xFF ends the page and 0xFE the text. */
static void *story_note(void)
{
    uint8_t c;

    if (text_wait) {
        if (--text_wait)
            return 0;
        box_y = 0;
        box_h = 64;
        sp_far16(box_clear, VIEW);
        text_x = 8;
        text_y = 0;
        return (void *)(orig8(text - 1) == 0xFE);
    }
    c = orig8(text++);
    if (c) {
        story_letter(c);
        c = orig8(text++);
        if (c) {
            story_letter(c);
            return 0;
        }
    }
    c = orig8(text++);
    if (c)
        text_wait = 24;
    else {
        text_x = 0;
        text_y += 16;
    }
    return 0;
}

void *story_run(void *ending)
{
    text = ending ? O_ENDING : O_STORY;
    text_x = 8;
    text_y = 0;
    text_wait = 0;
    sp_far16(story_screen, VIEW);
    sp_far16(screen_new_show, VIEW);
    while (!tune_play(TUNE_STORY, story_note, MENU))
        ;
    return 0;
}
