/* The tables of the original that the rules use, from its memory. */
#include <string.h>
#include "inside.h"

/* `o` is where the original's address 0x5B00 is. On the Next only a page of it
 * is there at a time, so far.c gives the pieces. */
void take_things(const uint8_t *o, uint8_t first, uint8_t count)
{
    static uint8_t zone;
    start_t *s = starts + first;
    thing_t *t = things + first;

    if (!first)
        zone = 0;
    for (; count; --count, ++first, ++s, ++t, o += 16) {
        s->x = o[13];
        s->y = o[14];
        t->type = o[6];
        t->spd = o[8];
        t->anim = o[10];
        t->dir0 = o[12];
        t->home = first;
        if (o[15] & 0x80)
            zone_first[++zone] = first + 1;
    }
}

/* `o` is where 0x8400 is, and 0x877F, 0x87E9, 0x884A and 0x9A34 after it. */
void take_steps(const uint8_t *o)
{
    uint8_t n;

    memcpy(steps, o, 256);
    o += 0x37F;
    for (n = 0; n != 11; ++n) {
        frames0[n] = o[2 * n];
        frames1[n] = o[2 * n + 22];
    }
    memcpy(blob_dirs, o + 0x6A, 16);
    memcpy(slides, o + 0xCB, 16);
}

void take_points(const uint8_t *o)
{
    memcpy(damage, o, 5);
    memcpy(points, o + 5, 4);
}

static const uint8_t types_room[FIRST_THING] = { T_PLAYER, T_TERRATRON, T_SHOT, T_SHOT, T_SHOT };
static const uint8_t anims_room[FIRST_THING] = { AN_PLAYER, AN_NONE, AN_TURN4, AN_TURN3, AN_TURN4 };
BANK_TABLE(uint8_t, types);
BANK_TABLE(uint8_t, anims);

void rules_first(void)
{
    uint8_t n;

    for (n = 0; n != ZONES; ++n)
        g.order[n] = n;
    for (n = 0; n != FIRST_THING; ++n) {
        g.live[n].x = GONE;
        g.live[n].type = types[n];
        g.live[n].anim = anims[n];
        g.live[n].spd = types[n] == T_SHOT ? 4 : 0;
        g.live[n].dir0 = 0;
    }
    g.live[FIRST_THING].x = END;
    swing4_by = swing3_by = 2;
}

#ifdef HOST
void rules_take(const uint8_t *o)
{
    take_things(o + 0x1600, 0, THINGS);
    take_steps(o + 0x2900);
    take_points(o + 0x3F34);
    rules_first();
}
#endif
