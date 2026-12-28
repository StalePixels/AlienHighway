/* The rules on this computer, from the state that a game on the Next started
 * with: replay TAPE START KEYS. It prints the state at each pass, as probe.lua
 * does. START is what the probe saved. KEYS has a byte for each pass. */
#include <stdio.h>
#include <stdlib.h>
#include "rules/inside.h"

static uint8_t tape[65536], start[2600], keys[20000];
static long turn, count;

void show_pass(void)
{
    const thing_t *t;

    printf("%ld %04x %d %d %d %d %d %d", turn, g.seed, g.zone, g.energy, g.cells, g.time, g.message, g.ticks);
    for (t = g.live; t->x != END; ++t)
        printf(" %02x%04x%02x%02x%02x%02x", t->x, t->x == GONE ? 0 : t->y, t->x == GONE ? 0 : t->frame, t->type, t->x == GONE ? 0 : t->dir, t->x == GONE ? 0 : t->spd);
    printf("\n");
    if (turn == count)
        exit(0);
}

void show_event(uint8_t what, uint16_t arg) { (void)what; (void)arg; }

/* The probe does the same at the same pass. */
uint8_t ask_keys(void)
{
    if (turn % 10 == 0)
        g.energy = 21;
    if (turn % 60 == 30) {
        g.live[0].x = g.live[1].x = 0x24;
        g.live[0].y = 400 + turn / 60 * 176 % 5000;
        g.live[1].y = g.live[0].y + 12;
    }
    g.keys = keys[turn++];
    return 0;
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    const uint8_t *p = start;
    int n;

    if (argc != 4) return 2;
    fseek(f, 8905, SEEK_SET);
    if (fread(tape, 1, 39000, f) != 39000) return 2;
    fclose(f);
    rules_take(tape);
    f = fopen(argv[2], "rb");
    if (fread(start, 1, 38 + 2400, f) != 38 + 2400) return 2;
    fclose(f);
    f = fopen(argv[3], "rb");
    count = (long)fread(keys, 1, sizeof keys, f);
    fclose(f);
    g.seed = p[0] | p[1] << 8;
    swing4_wait = p[2]; swing3_wait = p[3]; swing4_by = (int8_t)p[4]; swing3_by = (int8_t)p[5];
    for (n = 0; n != 32; ++n) g.order[n] = p[6 + n];
    for (n = 0, p += 38; n != THINGS; ++n, p += 10) {
        things[n].type = p[4]; things[n].dir = p[5]; things[n].spd = p[6];
        things[n].anim = p[7]; things[n].dir0 = p[8];
    }
    g.live[FIRST_THING].x = END;
    rules_game();
    return 0;
}
