/* The sounds of the original as levels, one for each video line of 224
 * T-states: speaker TAPE NAME. NAME is shot, bump, start or door. */
#include <stdio.h>
#include <string.h>
#include "z80.h"

static uint64_t from, on_t;
static int on;
static uint8_t levels[4096];
static long n;

static uint8_t port_in(uint16_t p) { (void)p; return 0xFF; }

static uint64_t part;
static void port_out(uint16_t p, uint8_t v)
{
    int now_on = (v & 0x10) != 0;
    uint64_t t = now;

    (void)p;
    if (!from) from = on_t = t;
    if (now_on == on) return;
    /* Lines that end before this change. */
    while (from + (uint64_t)(n + 1) * 224 <= t && n < 4096) {
        uint64_t end = from + (uint64_t)(n + 1) * 224;
        if (on) part += end - on_t;
        levels[n++] = (uint8_t)(0x40 + part / 2);
        part = 0;
        on_t = end;
    }
    if (on) part += t - on_t;
    on_t = t;
    on = now_on;
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    long i;

    if (argc != 3) return 2;
    fseek(f, 8905, SEEK_SET);
    if (fread(mem + 0x5B00, 1, 39000, f) != 39000) return 2;
    fclose(f);
    fast = 1;
    sp = 0x5F00;
    push(0x0001);
    if (!strcmp(argv[2], "shot") || !strcmp(argv[2], "bump")) {
        mem[0x8815] = argv[2][0] == 's' ? 2 : 0x10;
        pc = 0x91B2;
    } else if (argv[2][0] == 's') {
        pair_set(H, 0x54A0);
        pc = 0xA4F5;
    } else {
        pair_set(H, 0x0204); pair_set(D, 0x1E28);
        pc = 0x922F;
    }
    while (pc != 1) step();
    for (i = 0; i != n; ++i) printf("%d ", levels[i]);
    printf("\n");
    return 0;
}
