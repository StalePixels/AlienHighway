/* How everything moves, and what happens when two things meet. */
#include "inside.h"

/* What a meeting does. The table has a row for each type that moves, and a
 * column for each type that it meets. Column 7 is also the end of the road. */
enum {
    WALL, SHOT_HITS_ME, HURTS_ME, DISC_HURTS_ME, STEP_ON_RISER, PUSH_TERRATRON, PUSH_BARREL,
    SHOT_AT_PLAYER, PASS, KILL, KILL_BLOB, SHOT_ENDS, SHOT_AT_CANISTER, SHOT_AT_BARREL,
    HURT_PLAYER, I_AM_SHOT, BLOB_IS_SHOT, HOP, BLOB_TURNS, TURN_BACK, DISC_HURTS_PLAYER,
    SLOW, RISER_WAITS, TAKE_CELL, SLIDE, AT_GATE, ROLL_ON
};

static const uint8_t meetings_room[11][11] = {
    { WALL, SHOT_HITS_ME, HURTS_ME, HURTS_ME, HURTS_ME, DISC_HURTS_ME, HURTS_ME, WALL, STEP_ON_RISER, PUSH_TERRATRON, PUSH_BARREL },
    { SHOT_AT_PLAYER, PASS, KILL, KILL, KILL_BLOB, SHOT_AT_PLAYER, PASS, SHOT_ENDS, SHOT_AT_CANISTER, PASS, SHOT_AT_BARREL },
    { HURT_PLAYER, I_AM_SHOT, HOP, HOP, HOP, HOP, HOP, HOP, STEP_ON_RISER, HOP, HOP },
    { HURT_PLAYER, I_AM_SHOT, HOP, HOP, HOP, HOP, PASS, HOP, STEP_ON_RISER, HOP, HOP },
    { HURT_PLAYER, BLOB_IS_SHOT, BLOB_TURNS, BLOB_TURNS, BLOB_TURNS, BLOB_TURNS, BLOB_TURNS, BLOB_TURNS, STEP_ON_RISER, BLOB_TURNS, BLOB_TURNS },
    { DISC_HURTS_PLAYER, SHOT_HITS_ME, TURN_BACK, TURN_BACK, TURN_BACK, TURN_BACK, PASS, TURN_BACK, STEP_ON_RISER, TURN_BACK, TURN_BACK },
    { SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW },
    { SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW },
    { RISER_WAITS, PASS, PASS, PASS, PASS, PASS, RISER_WAITS, RISER_WAITS, RISER_WAITS, RISER_WAITS, RISER_WAITS },
    { SLOW, PASS, SLOW, SLOW, SLOW, TAKE_CELL, SLIDE, SLIDE, STEP_ON_RISER, AT_GATE, SLOW },
    { SLOW, SHOT_HITS_ME, SLOW, SLOW, SLOW, SLOW, SLOW, SLOW, STEP_ON_RISER, SLOW, ROLL_ON },
};

static const uint8_t (*meetings)[11] = meetings_room;

/* The number of an alien in the tables of damage and points. */
static uint8_t alien(uint8_t type)
{
    return (type & 0x0F) - 2;
}

static uint8_t worth(uint8_t type)
{
    return points[type == T_HUNTER ? 3 : type - 2];
}

static void player_dies(thing_t *p)
{
    thing_burst(p);
    g.sounds |= SND_PLAYER;
}

static void slow(thing_t *a)
{
    a->spd = (a->spd & ~SPD_ROLL) >> 1;
}

static void bump(thing_t *a)
{
    if (a->type == T_PLAYER) {
        if (!(speed_wait & 0x80))
            g.sounds |= SND_BUMP;
        a->spd >>= 1;
        speed_wait = a->spd ? 4 : 0;
    } else if (a->type == T_SHOT)
        g.sounds |= SND_BUMP;
}

static void push_barrel(thing_t *a, thing_t *b)
{
    b->dir = a->dir;
    b->spd = (b->type & 0x10 ? a->spd : a->spd >> 1) | SPD_ROLL;
    bump(a);
}

/* `a` meets `b`, or the end of the road when b is 0. Returns 1 when `a` goes on
 * and looks for the next thing. */
static uint8_t meet(thing_t *a, thing_t *b)
{
    uint8_t what = meetings[a->type & 0x0F][b ? b->type & 0x0F : 7];
    uint8_t d;

    if (what == STEP_ON_RISER) {
        if (b->type == T_RISER && ((b->dir & DIR_HIDE) || g.anims[b->anim] == 0)) {
            b->dir = 0xC0;
            return 1;
        }
        what = meetings[a->type & 0x0F][7];
    }
    switch (what) {
    case WALL:
        bump(a);
        return 0;
    case PASS:
        return 1;
    case SHOT_HITS_ME:
        if (a->anim != AN_PLAYER)
            b->x = GONE;
        return 1;
    case DISC_HURTS_ME:
        if (b->type == T_CELL) {
            bump(a);
            return 0;
        }
        /* and as the others */
    case HURTS_ME:
        if (b->spd & SPD_BURST)
            return 1;
        if (b->type == T_PIT) {
            bump(a);
            return 0;
        }
        if (!stun)
            stun = 1;
        if (b->type == T_DISC)
            b->dir = (b->dir + 4) & ~8;
        else if (b->type != T_ARROW)
            b->x = GONE;
        energy_lose(damage[alien(b->type)]);
        if (!g.energy)
            player_dies(a);
        return 0;
    case PUSH_TERRATRON:
        if (b->type & 0x10) {
            slow(a);
            return 0;
        }
        b->spd = 1;
        a->spd = 1;
        if (g.live[0].dir != last_push) {
            last_push = g.live[0].dir;
            b->dir = a->dir;
        }
        return 0;
    case PUSH_BARREL:
        push_barrel(a, b);
        return 0;
    case SHOT_AT_PLAYER:
        if (b->anim == AN_PLAYER)
            return 1;
        a->x = GONE;
        return 0;
    case KILL_BLOB:
        if (!g.anims[b->anim])
            return 1;
        /* and as the others */
    case KILL:
        if (b->spd & SPD_BURST)
            return 1;
        a->x = GONE;
        thing_burst(b);
        g.sounds |= SND_HIT;
        score_add(worth(b->type));
        return 0;
    case SHOT_ENDS:
        a->x = GONE;
        return 0;
    case SHOT_AT_CANISTER:
        if (b->type == T_RISER || (b->spd & SPD_BURST))
            return 1;
        a->x = GONE;
        b->frame += 2;
        if (b->frame >= 0xEE) {
            b->frame = 0x80;
            b->spd = SPD_BURST;
        }
        g.sounds |= SND_CANISTER;
        return 0;
    case SHOT_AT_BARREL:
        a->x = GONE;
        push_barrel(a, b);
        return 0;
    case DISC_HURTS_PLAYER:
        if (a->type == T_CELL)
            return 0;
        a->dir = (a->dir + 4) & ~8;
        goto hurt_player;
    case HURT_PLAYER:
        a->x = GONE;
    hurt_player:
        if (b->spd & SPD_BURST)
            return 1;
        energy_lose(damage[alien(a->type)]);
        if (!stun)
            stun = 1;
        if (!g.energy)
            player_dies(b);
        return 0;
    case BLOB_IS_SHOT:
        if (!g.anims[a->anim])
            return 1;
        /* and as the others */
    case I_AM_SHOT:
        b->x = GONE;
        thing_burst(a);
        g.sounds |= SND_HIT;
        score_add(worth(a->type));
        return 0;
    case HOP:
        a->dir = (uint8_t)rnd() & 7;
        return 0;
    case BLOB_TURNS:
        a->dir0 = (uint8_t)rnd() & 7;
        d = rnd() >> 8;
        a->dir = (d & blob_dirs[blob_way * 2]) | blob_dirs[blob_way * 2 + 1];
        return 0;
    case TURN_BACK:
        a->dir = (a->dir + 4) & ~8;
        return 0;
    case RISER_WAITS:
        a->dir = 0xC0;
        return 1;
    case TAKE_CELL:
        if (a->type == T_TERRATRON && b->type == T_CELL) {
            b->x = GONE;
            cell_taken();
            return 0;
        }
        break;
    case SLIDE:
        /* The Terratron meets something with a corner to it: it slides along. */
        if (a->type == T_TERRATRON) {
            if (b && b->type == T_RISER)
                return 0;
            d = g.live[0].dir;
            if (d & 1) {
                d *= 2;
                g.live[1].dir = g.live[1].dir == slides[d] ? slides[d + 1] : slides[d];
                return 0;
            }
        }
        break;
    case AT_GATE:
        if (g.zone == 31) {
            b->x = GONE;
            return 0;
        }
        break;
    case ROLL_ON:
        if (a->spd & SPD_ROLL) {
            d = a->spd &= ~SPD_ROLL;
            if (!(b->type & 0x10))
                d >>= 1;
            b->spd = d | SPD_ROLL;
            b->dir = a->dir;
            return 0;
        }
        if (a->spd < 2)
            return 0;
        break;
    }
    slow(a);
    return 0;
}

static void chase(thing_t *t)
{
    const thing_t *p = g.live;
    int16_t dy = (int16_t)(p->y - t->y);
    uint8_t d;

    if (dy == 0)
        d = p->x < t->x ? 2 : 6;
    else if (dy > 0)
        d = dy >= 0x28 ? 0 : p->x < t->x ? 1 : p->x == t->x ? 0 : 7;
    else
        d = dy < -0x28 ? 4 : p->x < t->x ? 3 : p->x == t->x ? 4 : 5;
    t->dir = d;
}

static void burst_step(thing_t *t)
{
    t->frame += 8;
    if (t->frame >= 0xDC) {
        t->frame -= 8;
        t->x = GONE;
        t->spd &= ~SPD_BURST;
        return;
    }
    if (!(t->type & 0x0F))
        g.sounds |= SND_PLAYER;
    else
        g.sounds |= (t->type & 0x0F) < 7 ? SND_HIT : SND_CANISTER;
}

/* One pass of one thing: a step, unless it meets something. */
static void thing_move(thing_t *a)
{
    const int8_t *s;
    thing_t *b;
    uint16_t y;
    uint8_t x, n;

    if (a->type == T_RISER) {
        x = a->x;
        y = a->y;
    } else {
        /* spd - 1, turned right by two bits, is the row of the table. */
        n = (a->spd & ~SPD_ROLL) - 1;
        n = (uint8_t)(n >> 2 | n << 6) + (uint8_t)(a->dir << 3);
        s = steps + n;
        x = a->x + (uint8_t)s[0];
        ++n;
        y = a->y + (uint8_t)steps[n];
        ++n;
        y += (uint16_t)(uint8_t)steps[n] << 8;
    }
    if (x >= LANES || (uint16_t)(y - near_y) >= 0x200) {
        if (a->type != T_PLAYER)
            meet(a, 0);
        else {
            energy_lose(1);
            if (!stun)
                stun = 1;
            if (!g.energy)
                player_dies(a);
        }
        return;
    }
    for (b = g.live; b->x != END; ++b) {
        if (b->x == GONE || (uint8_t)(b->x - x + 7) >= 15 || (uint16_t)(b->y - y + 7) >= 15 || a == b)
            continue;
        if (!meet(a, b))
            return;
    }
    if (a->type == T_RISER)
        return;
    a->x = x;
    a->y = y;
    switch (a->type) {
    case T_HOPPER:
        if (!hop_wait)
            a->dir = (uint8_t)rnd() & 7;
        break;
    case T_BLOB:
        n = rnd() >> 8;
        a->dir = (n & blob_dirs[blob_way * 2]) | blob_dirs[blob_way * 2 + 1];
        break;
    case T_SPINNER:
        if ((uint8_t)rnd() >= 0x32) {
            n = (uint8_t)rnd();
            if (n >= 0xF5)
                a->dir = (a->dir - 1) & 7;
            else if (n < 0x0A)
                a->dir = (a->dir + 1) & ~8;
            break;
        }
        /* and as a hunter */
    case T_HUNTER:
        chase(a);
        break;
    case T_BARREL:
        slow(a);
        break;
    }
}

static void player_move(thing_t *p)
{
    if (p->x >= GONE)
        return;
    if (p->spd & SPD_BURST) {
        p->dir = 0;
        burst_step(p);
        return;
    }
    if (stun) {
        if (stun >= 3) {
            p->frame = 0;
            stun = 0;
        } else {
            p->frame = 0x80 + ((uint8_t)rnd() & 3) * 16;
            ++stun;
            g.anims[AN_PLAYER] = 0;
        }
    }
    if (p->y >= ZONE_LENGTH && (uint16_t)(p->y - zone_y) >= ZONE_LENGTH)
        zone_enter();
    if (p->spd)
        thing_move(p);
}

void things_move(uint8_t first)
{
    thing_t *t = g.live + first;

    if (!first) {
        player_move(t);
        ++t;
    }
    for (; t->x != END; ++t) {
        if (t->x == GONE)
            continue;
        if (t->type != T_RISER) {
            if (!(t->spd & ~SPD_ROLL))
                continue;
            if (t->spd & SPD_BURST) {
                burst_step(t);
                continue;
            }
        }
        thing_move(t);
    }
}
