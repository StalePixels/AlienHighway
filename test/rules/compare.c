/* Plays the same game twice, with the original's code in a small Spectrum and
 * with src/rules, and compares the state at the start of each pass.
 *   compare TAPE SEED PASSES MODE [FILE]
 * MODE 0: random keys. 1: the same, and the player is moved along the road.
 * 2: straight to the end of the road. 3: in front of one thing after another. FILE gets a line of times for each pass. */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "z80.h"
#undef B
#include "rules/inside.h"

/* tape: the memory of the original, as the tape gives it, then as the game starts. */
static uint8_t rows[8], tape[65536];
static long passes, count;
static int mode;
static uint32_t dice;
static char (*lines)[6144];
static uint8_t *keys;
static FILE *times;
static uint32_t *took;                  /* T-states of the original before each pass */

static uint8_t port_in(uint16_t p)
{
    uint8_t v = 0x1F;
    int i;

    for (i = 0; i != 8; ++i)
        if (!((p >> 8) & (1 << i)))
            v &= ~rows[i];
    return v | 0xE0;
}
static void port_out(uint16_t p, uint8_t v) { (void)p; (void)v; }

static uint32_t roll(void) { dice = dice * 1664525u + 1013904223u; return dice >> 8; }

static void keys_make(void)
{
    long n;
    int left = 0;
    uint8_t k = 0;

    for (n = 0; n != passes + 1; ++n) {
        if (!left) {
            left = 2 + roll() % 12;
            k = roll() % 3 == 0 ? KEY_FIRE : 0;
            switch (roll() % 8) {
            case 0: k |= KEY_SLOWER; break;
            case 1: case 2: case 3: k |= KEY_FASTER; break;
            case 4: k |= KEY_LEFT; left = 2 + roll() % 4; break;
            case 5: k |= KEY_RIGHT; left = 2 + roll() % 4; break;
            }
        }
        --left;
        keys[n] = mode == 2 ? 0 : k;
    }
}

/* What a test changes before pass n: energy, and the place on the road. */
typedef struct { uint8_t on, x, cargo; uint16_t y; } place_t;
static place_t *places;

static int move_at(long n, uint16_t *y, uint8_t *x, uint8_t *cargo)
{
    *x = 0x24;
    *cargo = 1;
    if (mode == 3 && n % 40 == 20) {
        /* In front of some thing, often with the Terratron between. */
        place_t *p = places + n;
        if (!p->on) {
            uint8_t *t = mem + 0x7100 + 16 * (roll() % 240);
            p->on = 1;
            p->x = t[0] < 0x49 ? t[0] : 0x24;
            p->y = (uint16_t)(t[1] | t[2] << 8) - 20 - roll() % 8;
            if (p->y < 200 || p->y > 5600) p->y = 200;
            p->cargo = roll() % 3 != 0;
            if (p->cargo) p->y -= 12;
        }
        *x = p->x; *y = p->y; *cargo = p->cargo;
        return 1;
    }
    if (mode == 1 && n % 150 == 100) { *y = 200 + (n / 150 * 1237 + dice % 997) % 5200; return 1; }
    if (mode == 2 && n == 1) { *y = 0x1500; return 1; }
    return 0;
}

/* The place on the screen, which the original keeps beside x and y. */
static void place_set(uint16_t a)
{
    uint16_t y = mem[a + 1] | mem[a + 2] << 8;
    uint16_t at = 0xFCC3 - ((y + mem[a]) >> 1) * 32 + ((y - mem[a]) >> 3);

    mem[a + 3] = (uint8_t)at;
    mem[a + 4] = at >> 8;
    mem[a + 9] = ((y - mem[a]) & 6) * 2;
}

static void line(char *to, long n, uint16_t seed, int a, int b, int c, int d, int e, const uint8_t *score, int msg)
{
    sprintf(to, "%ld seed %04x zone %d energy %d cells %d time %d.%d score %d%d%d%d%d msg %d |", n, seed, a, b, c, d, e,
        score[0], score[1], score[2], score[3], score[4], msg);
}

static void original_line(long n)
{
    char *s = lines[n];
    uint16_t a;
    int i;
    int bar = mem[0x8819], half = mem[0x5100 | bar] == 0x77;

    line(s, n, mem[0x9C83] | mem[0x9C84] << 8, mem[0x881C], mem[0x8817], mem[0x8818], (bar - 0x98) * 2 + 1 + half,
        mem[0x881A] | mem[0x881B] << 8, mem + 0x9DA8, mem[0xACF7]);
    s += strlen(s);
    for (i = 0; i != 5; ++i) s += sprintf(s, " %d", mem[0x880F + i]);
    for (a = 0x8040; mem[a] != 0xFF; a += 16)
        if (mem[a] == 0xFE) s += sprintf(s, " -");
        else s += sprintf(s, " %02x:%02x,%04x,%02x,%d,%02x", mem[a + 6], mem[a], mem[a + 1] | mem[a + 2] << 8, mem[a + 5], mem[a + 7], mem[a + 8]);
}

static void original(uint16_t seed)
{
    long n = 0;
    int start = 0;
    uint16_t y;
    uint8_t x, cargo;
    uint64_t last = 0;

    memcpy(mem, tape, 65536);
    pc = 0x87AB; reg_r = 0x80;
    while (now < 2000000000ull) {
        switch (pc) {
        case 0x89C6: rows[6] = 1; break;
        case 0x89CD: rows[6] = 0; break;
        case 0xA415: rows[3] = 16; break;
        case 0x885A: rows[3] = 0; start = 1; break;
        case 0x9ED4: start = 3; break;
        case 0x8AF0: if (start == 3) { start = 2; mem[0x9C83] = (uint8_t)seed; mem[0x9C84] = seed >> 8; }
            if (start == 1) { mem[0x9C83] = (uint8_t)seed; mem[0x9C84] = seed >> 8; start = 2; memcpy(mem + 0x9C85, "\2\2\0\0", 4); memcpy(tape, mem, 65536); } break;
        case 0xA12E: rows[6] = 1; break;
        case 0xA48E: if (start) { lines[n][0] = 0; count = n; return; } break;
        case 0x8880:
            rows[6] = 0;
            if (move_at(n, &y, &x, &cargo)) {
                mem[0x8041] = (uint8_t)y; mem[0x8042] = y >> 8;
                if (cargo) { y += 12; mem[0x8051] = (uint8_t)y; mem[0x8052] = y >> 8; mem[0x8050] = x; }
                mem[0x8040] = x; mem[0x8047] = 0; mem[0x8048] = 1; place_set(0x8040); place_set(0x8050); mem[0x8300] = 0;
            }
            if (mode && n % 10 == 0) mem[0x8817] = 21, mem[0x9A31] = 0xA4, mem[0x9A32] = 0x51;
            if (mode == 2 && n == 1) mem[0x8818] = 7;
            original_line(n);
            took[n] = (uint32_t)(now - last);
            last = now;
            if (n == passes) { count = n; return; }
            memset(rows, 0, 8);
            if (keys[n] & KEY_FIRE) rows[7] |= 1;
            if (keys[n] & KEY_FASTER) rows[2] |= 1;
            if (keys[n] & KEY_SLOWER) rows[1] |= 1;
            if (keys[n] & KEY_RIGHT) rows[6] |= 2;
            if (keys[n] & KEY_LEFT) rows[6] |= 4;
            ++n;
        }
        step();
    }
    printf("the original does not end: pass %ld, pc %04x\n", n, pc);
    exit(1);
}

static long turn, bad;
static jmp_buf out;
static char mine[6144], before[6144];

static uint8_t heard, moving, near, shots, enters;

/* What the time of a pass depends on. */
void show_pass(void)
{
    const thing_t *t;

    heard = g.sounds; moving = near = shots = 0;
    for (t = g.live; t->x != END; ++t) {
        ++near;
        if (t->x != GONE && t->spd) ++moving;
        if (t->x != GONE && t->type == T_RISER) ++shots;
    }
}
static uint16_t first_seed;

/* The noise of the end screens takes random numbers that nothing else sees. */
void show_event(uint8_t what, uint16_t arg) { (void)arg; enters = 1; if (what == EV_END_PAGE) g.seed = first_seed; }

uint8_t ask_keys(void)
{
    char *s = mine;
    thing_t *t;
    uint16_t y;
    uint8_t x, cargo;
    int i;

    if (move_at(turn, &y, &x, &cargo)) {
        if (cargo) { g.live[1].y = y + 12; g.live[1].x = x; }
        g.live[0].y = y; g.live[0].x = x; g.live[0].dir = 0; g.live[0].spd = 1;
    }
    if (mode && turn % 10 == 0) g.energy = 21;
    if (mode == 2 && turn == 1) g.cells = 7;
    line(s, turn, g.seed, g.zone, g.energy, g.cells, g.time, g.bar, g.score, message_low);
    s += strlen(s);
    for (i = 0; i != 5; ++i) s += sprintf(s, " %d", g.anims[15 + i]);
    for (t = g.live; t->x != END; ++t)
        if (t->x == GONE) s += sprintf(s, " -");
        else s += sprintf(s, " %02x:%02x,%04x,%02x,%d,%02x", t->type, t->x, t->y, t->frame, t->dir, t->spd);
    if (strcmp(mine, lines[turn])) {
        printf("seed: different at pass %ld, keys %02x\nwas      %s\noriginal %s\nours     %s\n", turn, turn ? keys[turn - 1] : 0, before, lines[turn], mine);
        bad = 1;
        longjmp(out, 1);
    }
    strcpy(before, mine);
    if (times && turn) fprintf(times, "%u %d %d %d %d %d %d %d\n", took[turn], g.drawn, near, moving, shots, heard, enters, g.zone);
    enters = 0;
    if (turn == count) longjmp(out, 1);
    g.keys = keys[turn++];
    return 0;
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    uint16_t seed = (uint16_t)atoi(argv[2]);

    passes = atol(argv[3]);
    mode = atoi(argv[4]);
    if (argc > 5) times = fopen(argv[5], "w");
    fseek(f, 8905, SEEK_SET); if (fread(tape + 0x5B00, 1, 39000, f) != 39000) return 2;
    fseek(f, 47909, SEEK_SET); if (fread(tape + 0xF358, 1, 176, f) != 176) return 2;
    fclose(f);
    lines = malloc((passes + 2) * sizeof *lines);
    keys = malloc(passes + 2);
    took = calloc(passes + 2, sizeof *took);
    places = calloc(passes + 2, sizeof *places);
    dice = seed * 7919u + 13;
    keys_make();
    original(seed);
    rules_take(tape + 0x5B00);
    g.seed = first_seed = seed;
    g.live[FIRST_THING].x = END;
    if (!setjmp(out)) {
        rules_game();
        if (turn != count) { printf("ours ends at %ld, the original at %ld\n", turn, count); bad = 1; }
    }
    printf("seed %d mode %d: %ld passes, %s; %.70s\n", seed, mode, turn, bad ? "DIFFERENT" : "the same", before[0] ? strstr(before, "zone") : "");
    return (int)bad;
}
