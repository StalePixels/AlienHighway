/* The start of a game, the zones, messages, score and energy. */
#include <string.h>
#include "inside.h"

static start_t starts_room[THINGS];
start_t *starts = starts_room;
static int8_t steps_room[256];
int8_t *steps = steps_room;
uint8_t hop_wait, blob_wait, blob_way;
uint8_t stun, hurt, too_near, last_push;
uint8_t speed_wait, turn_wait, fire_wait, shot_range;
uint8_t message_low, message_kept, message_after, message_wait;
uint8_t swing4_wait, swing3_wait;
int8_t swing4_by, swing3_by;

/* The original's random numbers. All of them come from one row. */
uint16_t rnd(void)
{
    uint16_t s = g.seed, h = ((uint16_t)(uint8_t)s << 8) | 0xFD, r;
    uint8_t a = s >> 8, c;

    c = h < s;
    h -= s;
    if (c) {
        c = a == 0;
        --a;
    }
    r = h - s - c;
    c = h < s || (c && h == s);
    h = r;
    if (c) {
        c = a == 0;
        --a;
    }
    r = h - a - c;
    c = h < a || (c && h == a);
    if (c)
        ++r;
    g.seed = r;
    return r;
}

static void thing_start(thing_t *t)
{
    uint8_t n = t->type & 0x0F;

    t->frame = t->type & 0x10 ? frames1[n] : frames0[n];
    t->dir = t->dir0 & 7;
    if (t->type == T_RISER)
        t->anim = AN_SWING4 + ((uint8_t)rnd() & 3);
    if (t->spd >= 5 || n >= 9 || n == 0)
        t->spd = 0;
}

BANK_ARRAY(uint8_t, both, 2 * ZONES);

/* Takes `count` zones from place `at`: each next one goes to the end or to the
 * front. */
static void zones_mix(uint8_t at, uint8_t count)
{
    uint8_t first = ZONES, last, n, *o = g.order + at;

    both[first] = o[0];
    last = first + 1;
    for (n = 1; n != count; ++n) {
        if ((uint8_t)rnd() >= 0x80)
            both[--first] = o[n];
        else
            both[last++] = o[n];
    }
    memcpy(o, both + first, count);
}

void zones_new(void)
{
    uint8_t n, i, last, z;
    uint16_t base = 0;
    thing_t *t = things;
    const start_t *s;

    do
        n = (uint8_t)rnd() & 15;
    while (n >= 8);
    n += 9;
    do {
        zones_mix(3, 9);
        zones_mix(17, 10);
    } while (--n);

    /* The records go through in the order of the road, because each riser takes
     * a random number. */
    for (i = 0; i != ZONES; ++i, base += ZONE_LENGTH) {
        z = g.order[i];
        last = zone_first[z + 1];
        for (n = zone_first[z]; n != last; ++n) {
            s = starts + n;
            t = things + n;
            t->x = s->x;
            t->y = base + s->y;
            thing_start(t);
        }
    }
    for (n = 0; n != FIRST_THING; ++n)
        thing_start(g.live + n);
    g.live[0].x = 0x24;
    g.live[0].y = 0x00E8;
    g.live[1].x = 0x24;
    g.live[1].y = 0x00F0;
    g.live[0].anim = AN_PLAYER;
    g.live[0].type = T_PLAYER;
    g.live[FIRST_THING].x = END;
}

void zone_list(void)
{
    thing_t *l = g.live + FIRST_THING, *t;
    uint8_t n, i, z, last, count = NEAR_MAX;
    uint16_t y;

    for (t = l; t->x != END; ++t)
        things[t->home] = *t;
    if (g.cells == 7)
        for (n = zone_first[ZONES - 1]; n != THINGS; ++n)
            if (things[n].type == T_ARROW)
                things[n].x = GONE;
    if (g.live[0].y < ZONE_LENGTH)
        g.live[0].y = ZONE_LENGTH;
    y = g.live[0].y;
    zone_y = ZONE_LENGTH;
    g.zone = 1;
    while ((uint16_t)(y - zone_y) >= ZONE_LENGTH) {
        zone_y += ZONE_LENGTH;
        ++g.zone;
    }
    draw_y = zone_y - 0x30;
    near_y = draw_y - 0x80;
    for (i = 0; i != ZONES && count; ++i) {
        z = g.order[i];
        last = zone_first[z + 1];
        for (n = zone_first[z]; n != last; ++n) {
            t = things + n;
            if (t->x >= GONE || (uint16_t)(t->y - near_y) >= 0x200)
                continue;
            *l = *t;
            ++l;
            if (--count == 0)
                break;
        }
    }
    l->x = END;
    for (n = 0, t = things; n != THINGS; ++n, ++t)
        if (t->frame >= 0x80 && t->frame < 0xE0) {
            t->x = GONE;
            t->spd &= ~SPD_BURST;
        }
}

void message_show(uint8_t n)
{
    if (n < 8)
        message_low = n;
    g.message = n;
}

void message_low_show(uint8_t n)
{
    if (message_low > n)
        message_show(n);
}

void message_clear(void)
{
    message_low = MSG_NONE;
    g.message = MSG_NONE;
}

void zone_enter(void)
{
    zone_list();
    if (!message_wait)
        message_after = message_low;
    if (g.zone < 32) {
        g.message_zone = 31 - g.zone;
        message_show(g.message_zone < 10 ? MSG_ZONE1 : MSG_ZONE2);
        message_wait = 20;
    }
    show_event(EV_ZONE, 0);
}

void score_add(uint8_t tens)
{
    uint8_t *d;

    do {
        d = g.score + 4;
        for (;;) {
            if (*d == 0)
                *d = 1;
            if (++*d != 11)
                break;
            *d = 1;
            if (d == g.score)
                break;
            --d;
        }
    } while (--tens);
}

void energy_lose(uint8_t n)
{
    do {
        if (g.energy == 0)
            return;
        --g.energy;
    } while (--n);
    hurt = 3;
    if (g.energy < 5)
        message_low_show(MSG_ENERGY_LOW);
}

void thing_burst(thing_t *t)
{
    t->spd |= SPD_BURST;
    t->frame = 0x80;
}

void wait_passes(uint8_t n)
{
    do
        pass_draw();
    while (--n);
}

static uint16_t tone;

static void cell_wait(void)
{
    wait_passes(1);
}

/* The Terratron takes a part: full energy, and it turns up and down again. */
void cell_taken(void)
{
    uint8_t n, kept;

    ++g.cells;
    kept = message_low;
    message_show(MSG_ENERGISE);
    g.energy = g.energy > 21 - 4 ? 21 : g.energy + 4;
    for (n = 2; n != FIRST_THING; ++n)
        g.live[n].x = GONE;
    g.live[0].spd = 0;
    g.live[0].frame = 0;
    g.anims[AN_PLAYER] = g.live[0].dir * 2;
    g.live[1].spd = 0;
    g.sounds = 0;
    hurt = 0;
    tone = 0x1080;
    score_add(100);
    for (n = 0; n != 3; ++n) {
        cell_wait();
        tone = (tone & 0xFF00) | (uint8_t)((uint8_t)tone + ((uint8_t)rnd() & 15) + 1);
        show_event(EV_BEEP, tone);
        cell_wait();
        cell_wait();
        g.live[1].frame += 2;
    }
    for (n = 0; n != 3; ++n) {
        cell_wait();
        tone = (tone & 0xFF00) | (uint8_t)((uint8_t)tone - ((uint8_t)rnd() & 15) - 1);
        show_event(EV_BEEP, tone);
        g.live[1].frame -= 2;
    }
    if (kept == MSG_NONE || (kept == MSG_ENERGY_LOW && g.energy >= 5))
        message_clear();
    else
        message_show(kept);
}
