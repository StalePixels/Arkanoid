/* The rules on this computer. From each state in a log of the original it plays one
 * pass, and compares what the player sees with the next state in the log.
 *   host TAPE LOG
 * With a round as well, it plays a whole game from that round, with the keys and
 * the chance of the log, and prints the state at each pass:
 *   host TAPE LOG ROUND */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/state.c"
#include "rules/blocks.c"
#include "rules/bat.c"
#include "rules/ball.c"
#include "rules/alien.c"
#include "rules/last.c"
#include "rules/round.c"

static uint8_t tape[65536], mem[65536];
static const struct { long at; unsigned to, n; } blocks[] = {
    { 8983, 0x88B8, 8000 }, { 17001, 0xA7E4, 20080 }, { 37115, 0x61D7, 9000 }, { 46119, 0x84FF, 961 } };
static uint8_t key, bits, asked;

uint8_t orig8(uint16_t a) { return mem[a]; }
static int playing;
uint8_t any_key(void) { return 0; }

/* A state of the original, by its own addresses. original.lua has the same list. */
static const unsigned fields[] = { 0x94b8, 0x94ba, 0x94c0, 0x94c1, 0x94c2, 0x94c4, 0x94c5, 0x94db, 0x94dc, 0x94dd, 0x94de, 0x94ee, 0x94ef, 0x94f0,
    0x94f3, 0x955a, 0x955b, 0x955c, 0x955d, 0x955e, 0x95f2, 0x95f5, 0x95f6, 0x95f7, 0x95f8, 0x95f9, 0x9590, 0x9591, 0x9f02, 0x9f03, 0x9ede,
    0x9f79, 0x94e5, 0x94e6, 0x94e7, 0x94ed, 0x94e1, 0x94e2, 0x94df };
#define FIELDS (sizeof fields / sizeof *fields)
typedef struct { unsigned n; uint8_t of[65536 - 0x9000], attr[768], cells[240]; } state_t;
#define O(a) s->of[(a) - 0x9000]
#define O2(a) (O(a) | O((a) + 1) << 8)

static unsigned hex(const char *p) { unsigned v; sscanf(p, "%2x", &v); return v; }

static int state_read(state_t *s, char *line)
{
    char *w[14], *p = strtok(line, " \n");
    unsigned n = 0, i, k;

    while (p && n < 14) {
        w[n++] = p;
        p = strtok(0, " \n");
    }
    if (n < 13)
        return 0;
    memset(s, 0, sizeof *s);
    s->n = (unsigned)atoi(w[1]);
    for (i = 0; i != FIELDS; ++i)
        O(fields[i]) = hex(w[4] + i * 2);
    for (k = 0; k != 3; ++k) {
        for (i = 0; i != 8; ++i)
            O(0x94F6 + k * 17 + (i < 6 ? i : i + 9)) = hex(w[5 + k] + i * 2);
        if (w[8 + k][2])
            for (i = 0; i != 11; ++i)
                O(0x9529 + k * 16 + (i < 6 ? i : i + 5)) = hex(w[8 + k] + i * 2);
    }
    for (i = 0; i != 23 * 22; ++i)
        s->attr[(i / 22 + 1) * 32 + i % 22 + 1] = hex(w[11] + i * 2);
    if (w[12][0] != '-')
        for (i = 0; i != BLOCKS; ++i)
            s->cells[i] = hex(w[12] + i * 2);
    return 1;
}

static int flag(const state_t *s, uint8_t f) { return (O(0x94DC) & f) != 0; }

/* Our state from that of the original */
static void take(const state_t *s)
{
    unsigned n, a;
    int8_t d = (int8_t)O(0x94BA);

    round_no = O(0x94EF);
    for (n = 0; n != LEVEL_HEAD; ++n)
        level[n] = orig8((uint16_t)(O_LEVELS + round_no * LEVEL_SIZE + n));
    doh = O(0x9F02) != 0;
    if (!doh)
        blocks_load();
    lights_on = 0;
    for (n = 0; n != BLOCKS && !doh; ++n) {
        if (!(s->attr[(n / COLUMNS + 3) * 32 + n % COLUMNS * 2 + 1] & 7) && grid[n]) {
            grid[n] = 0;
            --blocks_left;
        }
        light[n] = grid[n] && s->cells[n] & 128 ? (s->cells[n] >> 4 & 7) + 1 : 0;
        if (light[n])
            lights_on = 1;
        if (grid[n] == SILVER)
            hits[n] = s->cells[n] & 7;
    }
    lives = O(0x94EE);
    for (n = 0; n != 5; ++n)
        score[n] = O(0x955A + n);
    bat_x = O(0x94B8);
    bat_wide = O(0x94C1);
    bat_look = 0;
    step = O(0x94C2) > WIDE_STEPS ? WIDE_STEPS : O(0x94C2);
    wider = flag(s, 0x20) || (step && !flag(s, 0x40));
    power = flag(s, 2) ? POWER_LASER : flag(s, 8) ? POWER_CATCH : flag(s, 0x10) ? POWER_THREE : flag(s, 0x80) ? POWER_DOOR : POWER_NONE;
    run = abs(d) >= 4 ? (uint8_t)(abs(d) - 3) : 0;
    way = d < 0 ? KEY_LEFT : d > 0 ? KEY_RIGHT : 0;
    held = O(0x94DD) > 1 && flag(s, 8) ? O(0x94DD) - 1 : 0;
    holds = O(0x94DE);
    speed = O(0x94DB);
    clock_life = O2(0x94C4);
    tops = (uint8_t)(20 - O(0x94F3));
    for (n = 0; n != BALLS; ++n) {
        a = 0x94F6 + n * 17;
        balls[n].x = O2(a);
        balls[n].y = O2(a + 2);
        balls[n].angle = O(a + 4);
        balls[n].live = !O(a + 5);
    }
    capsule.on = flag(s, 1);
    a = O2(0x94E5);
    capsule.kind = O(0x94E7);
    capsule.x = (a & 31) << 3;
    capsule.y = (a >> 5 & 0xC0) | (a >> 8 & 7) | (a >> 2 & 0x38);
    shot.on = flag(s, 4);
    a = O2(0x94E1);
    shot.x = (a & 31) << 3 | O(0x94DF) / 12;
    shot.y = (a >> 5 & 0xC0) | (a >> 2 & 0x38);
    door = O(0x95F2);
    door_open = O(0x95F7) != 0;
    clock_round = O2(0x95F5);
    frame_time = O(0x95F9);
    for (n = 0; n != ALIENS; ++n) {
        a = 0x9529 + n * 16;
        aliens[n].state = !O(a + 5) ? ALIEN_NONE : doh ? ALIEN_SHOT : !(O(a + 5) & 2) ? ALIEN_COMES : O(a + 5) & 4 ? ALIEN_FLIES : ALIEN_BURSTS;
        aliens[n].x = O(a + 1);
        aliens[n].y = O(a + 3) > 0xE0 ? O(a + 3) - 256 : O(a + 3);
        aliens[n].frame = O(a + 4) >> 1;
        aliens[n].direction = O(a + 12) & 7;
        aliens[n].time = O(a + 15);
        aliens[n].side = 0;
    }
    gone_n = 0;
}

static char why[2000];
static uint8_t late[ALIENS];
static void say(const char *what, int ours, int theirs) { sprintf(why + strlen(why), " %s %d, not %d;", what, ours, theirs); }
#define NEAR(what, a, b, d) do { if (abs((int)(a) - (int)(b)) > (d)) say(what, a, b); } while (0)

/* What the player sees. `soft`: an alien bursts near here, so a ball can turn a pass
 * earlier or later. */
static int compare(const state_t *s, int soft)
{
    unsigned n, a, live = 0, theirs = 0;

    *why = 0;
    /* At the right wall the original throws a bat that gets wider out for a pass. */
    if (O(0x94B8) != 159 || !bat_wide)
        NEAR("bat", bat_x, O(0x94B8), 1);
    NEAR("width", bat_wide, O(0x94C1), 0);
    NEAR("speed", speed, O(0x94DB), 0);
    for (n = 0; n != BALLS; ++n) {
        live += balls[n].live != 0;
        theirs += !O(0x94F6 + n * 17 + 5);
    }
    NEAR("balls", live, theirs, 0);
    for (n = 0; n != BALLS && !soft; ++n) {
        a = 0x94F6 + n * 17;
        if (!balls[n].live || O(a + 5))
            continue;
        /* The original ends the pass of a ball that is as low as the bat. */
        NEAR("ball x", balls[n].x >> 8, O(a + 1), O(a + 3) >= 0xA8 ? speed : 1);
        NEAR("ball y", balls[n].y >> 8, O(a + 3), O(a + 3) >= 0xA8 ? speed : 1);
        NEAR("angle", balls[n].angle, O(a + 4), 0);
    }
    if (!doh)
        for (n = 0; n != BLOCKS; ++n)
            if (!grid[n] != !(s->attr[(n / COLUMNS + 3) * 32 + n % COLUMNS * 2 + 1] & 7))
                say("block", (int)n, grid[n]);
    if (!soft) {
        for (n = 0; n != 5; ++n)
            NEAR("score", score[n], O(0x955A + n), 0);
        NEAR("capsule", capsule.on, flag(s, 1), 0);
        if (capsule.on && flag(s, 1)) {
            a = O2(0x94E5);
            NEAR("capsule y", capsule.y, (a >> 5 & 0xC0) | (a >> 8 & 7) | (a >> 2 & 0x38), 1);
            NEAR("capsule kind", capsule.kind, O(0x94E7), 0);
        }
        /* The original looks at the key a pass later. */
        if (shot.on && flag(s, 4)) {
            a = O2(0x94E1);
            NEAR("shot y", shot.y, (a >> 5 & 0xC0) | (a >> 2 & 0x38), 8);
        }
    }
    for (n = 0; n != ALIENS && !doh; ++n) {
        a = 0x9529 + n * 16;
        if (late[n] || aliens[n].state != ALIEN_FLIES || !(O(a + 5) & 2) || !(O(a + 5) & 4))
            continue;
        NEAR("alien x", aliens[n].x, O(a + 1), 1);
        NEAR("alien y", aliens[n].y, O(a + 3), 1);
    }
    NEAR("lives", lives, O(0x94EE), 0);
    return !*why;
}

static int bursts(const state_t *s)
{
    int n, k = 0;

    for (n = 0; n != ALIENS; ++n)
        k += O(0x9529 + n * 16 + 5) && !(O(0x9529 + n * 16 + 5) & 4);
    return k;
}

/* ---- a whole game, for test/next/lockstep.py ---- */

static uint8_t free_keys[20000], free_chance[20000];
static unsigned keys_n, chance_n, keys_at, chance_at;

static void show(unsigned n)
{
    unsigned i;

    printf("N %u 0 %02x%02x%02x%02x%02x%02x%02x%02x", n, bat_x, bat_wide, power, speed, clock_life & 255, clock_life >> 8, lives, blocks_left);
    for (i = 0; i != 5; ++i)
        printf("%02x", score[i]);
    for (i = 0; i != BALLS; ++i)
        printf("%02x%02x%02x%02x%02x%02x", balls[i].x & 255, balls[i].x >> 8, balls[i].y & 255, balls[i].y >> 8, balls[i].angle, balls[i].live);
    for (i = 0; i != ALIENS; ++i)
        printf("%02x%02x%02x%02x%02x%02x%02x%02x", aliens[i].x & 255, aliens[i].x >> 8 & 255, aliens[i].y & 255, aliens[i].y >> 8 & 255,
               aliens[i].state, aliens[i].frame, aliens[i].direction, aliens[i].time);
    printf("%02x%02x%02x%02x%02x%02x%02x", capsule.on, capsule.x, capsule.y, capsule.kind, shot.on, shot.x, shot.y);
    for (i = 0; i != BLOCKS; ++i)
        printf("%02x", grid[i]);
    putchar('\n');
}

/* The order is that of src/main.c. */
static int whole_game(FILE *log_file, int first)
{
    char line[8192];
    unsigned n = 0;
    uint8_t r = PASS_CLEAR;

    while (fgets(line, sizeof line, log_file)) {
        if (line[0] == 'K' && keys_n != sizeof free_keys)
            free_keys[keys_n++] = (uint8_t)atoi(line + 2);
        if (line[0] == 'R' && chance_n != sizeof free_chance)
            free_chance[chance_n++] = (uint8_t)atoi(line + 2);
    }
    playing = 1;
    rules_start();
    game_new();
    round_no = (uint8_t)(first - 1);
    for (;;) {
        if (r == PASS_LOST) {
            things_clear();
            bat_wide = 0;
            if (!--lives)
                return 0;
        } else {
            if (r == PASS_LEAVE)
                leave_points();
            round_new();
        }
        life_new();
        do {
            show(n++);
            r = (uint8_t)(uintptr_t)rules_pass();
        } while (!r && n != 6000);
        if (r == PASS_WON || n == 6000)
            return 0;
    }
}

uint8_t chance(void)
{
    if (playing)
        return chance_n ? free_chance[chance_at++ % chance_n] & 1 : 0;
    return bits >> asked++ & 1;
}

uint8_t keys_read(void) { return playing ? free_keys[keys_at++ % keys_n] : key; }

int main(int argc, char **argv)
{
    static char line[8192];
    static state_t was, is;
    FILE *f = fopen(argv[1], "rb"), *log_file = fopen(argv[2], "r");
    unsigned n, have = 0, k = 0, wait = 0, passes = 0, bad = 0, soft_n = 0, ends = 0, burst_ours = 0, burst_theirs = 0;
    uint8_t r = 0;
    int ok, before, meeting = 0;

    if (argc < 3 || !f || !log_file || !fread(tape, 1, sizeof tape, f))
        return 1;
    for (n = 0; n != sizeof blocks / sizeof *blocks; ++n)
        memcpy(mem + blocks[n].to, tape + blocks[n].at, blocks[n].n);
    if (argc == 4)
        return whole_game(log_file, atoi(argv[3]));
    rules_start();
    while (fgets(line, sizeof line, log_file)) {
        if (line[0] == 'K')
            key = (uint8_t)atoi(line + 2);
        if (line[0] == 'W')
            wait = 2;                           /* the test changed the state here */
        if (line[0] != 'P' || !state_read(&is, line))
            continue;
        k = have && !wait && was.of[0x94EF - 0x9000] == is.of[0x94EF - 0x9000] && was.of[0x94EE - 0x9000] <= is.of[0x94EE - 0x9000];
        if (wait)
            --wait;
        if (have && !k)
            ++ends;
        if (k) {
            const state_t *s = &is;
            unsigned sound = O2(0x9590);
            int soft = sound >= S_ALIEN && sound <= S_ALIEN + 3;
            /* A ball that gets faster turns too, and the original does that later. */
            soft |= was.of[0x94F3 - 0x9000] == 1 && is.of[0x94F3 - 0x9000] == 20;
            /* It lets no alien go down while that shows its first picture. */
            for (n = 0; n != ALIENS; ++n)
                late[n] = !was.of[0x9529 - 0x9000 + n * 16 + 4] && was.of[0x9529 - 0x9000 + n * 16 + 15] >= 14;
            for (ok = 0, bits = 0; bits != 8 && !ok; ++bits) {
                take(&was);
                before = bursts(&was);
                asked = 0;
                r = (uint8_t)(uintptr_t)rules_pass();
                for (n = 0; n != ALIENS; ++n)
                    if (aliens[n].state == ALIEN_BURSTS && before == 0)
                        soft = 1;
                ok = (r == PASS_ON || doh) && compare(&is, soft);
                if (!asked)
                    break;
            }
            ++passes;
            soft_n += soft != 0;
            if (getenv("HOST_BURSTS"))
                for (n = 0; n != ALIENS; ++n)
                    if (aliens[n].state == ALIEN_BURSTS && was.of[0x9529 - 0x9000 + n * 16 + 5] & 4 && was.of[0x9529 - 0x9000 + n * 16 + 5] & 2)
                        printf("burst %u alien %d,%d ball %d,%d bat %d shot %d %d,%d\n", was.n, aliens[n].x, aliens[n].y, balls[0].x >> 8, balls[0].y >> 8, bat_x, shot.on, shot.x, shot.y);
            if (getenv("HOST_BURSTS") && bursts(&is) > bursts(&was))
                printf("theirs %u\n", was.n);
            burst_theirs += bursts(&is) > bursts(&was);
            for (n = 0, before = 0; n != ALIENS; ++n)
                before |= aliens[n].state == ALIEN_BURSTS && was.of[0x9529 - 0x9000 + n * 16 + 5] & 4 && was.of[0x9529 - 0x9000 + n * 16 + 5] & 2;
            burst_ours += before && !meeting;   /* a meeting can take some passes */
            meeting = before;
            if (!ok) {
                ++bad;
                if (bad <= 12 || getenv("HOST_ALL"))
                    printf("- pass %u:%s%s\n", was.n, r ? " it ends;" : "", why);
            }
        }
        was = is;
        have = 1;
    }
    printf("END %u %u %u %u %u %u\n", passes, bad, soft_n, ends, burst_ours, burst_theirs);
    return 0;
}
