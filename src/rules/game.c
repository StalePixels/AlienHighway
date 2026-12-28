/* The passes of a game and of the menu, the controls, and the end of the road. */
#include <string.h>
#include "inside.h"

static void shot_fire(void)
{
    const thing_t *p = g.live;
    thing_t *s;
    uint8_t n = 3;

    while (shot_life[--n])
        if (!n)
            return;
    shot_life[n] = shot_range;
    fire_wait = 2;
    s = g.live + 2 + n;
    s->x = p->x;
    s->y = p->y;
    s->dir = p->dir;
    g.sounds |= SND_SHOT;
}

/* g.keys to the speed, the direction and the shots of the player. */
void controls_apply(void)
{
    thing_t *p = g.live;
    uint8_t n, spd = p->spd;

    if (spd & SPD_BURST)
        return;
    speed_wait >>= 1;
    if (!speed_wait) {
        n = 0xFF;
        if (g.keys & KEY_SLOWER)
            n = spd - 1;
        else if (g.keys & KEY_FASTER) {
            n = spd + 1;
            if (n == 2 && too_near)
                n = 0xFF;
        }
        if (n < 3) {
            p->spd = n;
            if (n == 1)
                speed_wait = 0xFF;
        }
    }
    turn_wait >>= 1;
    if (!turn_wait) {
        turn_wait = 2;
        if (g.keys & KEY_RIGHT)
            p->dir = (p->dir + 1) & ~8;
        if (g.keys & KEY_LEFT)
            p->dir = (p->dir - 1) & 7;
    }
    for (n = 0; n != 3; ++n) {
        if (shot_life[n])
            --shot_life[n];
        else
            g.live[2 + n].x = GONE;
    }
    fire_wait >>= 1;
    if (!fire_wait && (g.keys & KEY_FIRE))
        shot_fire();
}

/* The counters that turn the pictures. */
void anims_step(void)
{
    uint8_t n;

    g.anims[AN_PLAYER] = g.live[0].dir * 2;
    if (swing4_wait)
        --swing4_wait;
    else {
        swing4_wait = 3;
        n = g.anims[AN_SWING4] + swing4_by;
        if (n >= 7) {
            swing4_by = -swing4_by;
            n = g.anims[AN_SWING4] + swing4_by;
        }
        g.anims[AN_SWING4] = n;
        n = g.anims[AN_TURN4] + 2;
        g.anims[AN_TURN4] = n >= 7 ? 0 : n;
    }
    if (swing3_wait)
        --swing3_wait;
    else {
        swing3_wait = 2;
        n = g.anims[AN_SWING3] + swing3_by;
        if (n >= 7) {
            swing3_by = -swing3_by;
            n = g.anims[AN_SWING3] + swing3_by;
        }
        g.anims[AN_SWING3] = n;
        n = g.anims[AN_TURN3] + 2;
        g.anims[AN_TURN3] = n >= 7 ? 0 : n;
    }
    g.anims[AN_FLIP] ^= 2;
}

/* The sound of the pass. Its noise takes random numbers. */
static void sound_choose(void)
{
    uint8_t n = 0, s = g.sounds;

    if (s & SND_SHOT)
        s = SND_SHOT;
    else if (s & SND_PLAYER) {
        s = SND_PLAYER;
        n = 9;
    } else if (hurt) {
        --hurt;
        s = SND_HURT;
        n = 9;
    } else if (s & SND_HIT) {
        s = SND_HIT;
        n = 8;
    } else if (s & SND_CANISTER) {
        s = SND_CANISTER;
        n = 12;
    }
    for (; n; --n)
        rnd();
    g.sounds = s;
}

/* How long the original takes for a pass. It waits when there are fewer than
 * eight things to draw, and it plays its sound before it goes on. These numbers
 * are a fit to the times of its code: test/rules has them. */
static void pass_time(uint8_t near, uint8_t moving)
{
    uint16_t t = 638 + ((uint16_t)near * moving * 7 >> 4) - (near * 27 >> 4);

    if (g.drawn > 8)
        t += (uint16_t)(g.drawn - 8) * 57;
    switch (g.sounds) {
    case SND_SHOT: t += 268; break;
    case SND_HIT: t += 144; break;
    case SND_BUMP: t += 348; break;
    case SND_CANISTER: t += 193; break;
    case SND_PLAYER:
    case SND_HURT: t += 353; break;
    }
    g.ticks = t;
}

void pass_draw(void)
{
    thing_t *t, *c = g.live + 1;
    uint8_t n = 0, near = 0, moving = 0;
    uint16_t dy;

    for (t = g.live; t->x != END; ++t) {
        ++near;
        if (t->x != GONE && (t->spd || t->type == T_RISER))
            ++moving;
        if (t->x == GONE || t->type == T_PIT || t->type == T_GATE || (uint16_t)(t->y - draw_y) >= 0x100)
            continue;
        ++n;
        if ((t->dir & DIR_HIDE) && !g.anims[t->anim])
            t->dir <<= 1;
    }
    g.drawn = n;

    /* The Terratron goes on only while the player is close behind it. */
    too_near = 0;
    if (c->spd) {
        dy = g.live[0].y + 12 - c->y;
        if ((uint8_t)(g.live[0].x + 12 - c->x) < 24 && dy < 24)
            too_near = (uint8_t)dy;
        else {
            c->spd >>= 1;
            last_push = 0xFF;
            too_near = 0xFF;
        }
    }
    sound_choose();
    pass_time(near, moving);
    show_pass();
    g.sounds = 0;
}

static void blob_step(void)
{
    if (--hop_wait == 0xFF)
        hop_wait = 10;
    if (--blob_wait == 0) {
        blob_wait = 15;
        blob_way = (uint8_t)rnd() & 7;
    }
}

/* The aliens are faster after the end of the road, until the next menu. */
static void aliens_faster(int8_t by)
{
    uint8_t n;
    thing_t *t = things;

    for (n = THINGS; n; --n, ++t)
        if ((t->type & 0x0F) < 5)
            t->spd += by;
}

static void aliens_as_before(void)
{
    if (g.again) {
        g.again = 0;
        aliens_faster(-1);
    }
}

static void game_start(void)
{
    uint8_t n;

    hop_wait = 10;
    blob_wait = 15;
    memset(g.anims, 0, sizeof g.anims);
    g.anims[AN_SWING3] = 4;
    g.anims[AN_TURN3] = 4;
    g.energy = 21;
    g.cells = 0;
    g.time = 14;
    g.bar = 1500;
    g.sounds = 0;
    blob_way = 0;
    speed_wait = turn_wait = fire_wait = 0;
    shot_range = 15;
    for (n = 0; n != 3; ++n) {
        shot_life[n] = 0;
        g.live[2 + n].x = GONE;
    }
    message_clear();
    message_after = MSG_NONE;
    message_wait = 0;
    stun = hurt = 0;
    zones_new();
    zone_list();
    g.live[0].spd = 1;
}

/* Returns 0 when the time is over. */
static uint8_t time_step(void)
{
    if (--g.bar)
        return 1;
    g.bar = 1500;
    --g.time;
    if (g.time == 0)
        return 0;
    if (g.time == 2)
        message_low_show(MSG_TIME_LOW);
    return 1;
}

static void message_again(uint8_t n)
{
    if (n == MSG_NONE)
        message_clear();
    else
        message_show(n);
}

/* One game to its end. Returns the message, or MSG_NONE at the end of the road. */
static uint8_t game_play(void)
{
    uint8_t n;

    do {
        n = ask_keys();
        if (n == ASK_ABANDON)
            return MSG_ABANDONED;
        if (n == ASK_PAUSE) {
            message_kept = message_low;
            message_low_show(MSG_PAUSE);
            show_event(EV_PAUSE, 0);
            if (message_wait) {
                message_wait = 0;
                n = message_after;
            } else
                n = message_kept;
            message_again(n);
        }
        controls_apply();
        anims_step();
        things_move(0);
        pass_draw();
        blob_step();
        if (g.zone >= 31 && g.live[1].y == 0x15B8)
            return MSG_NONE;
        if (!time_step())
            return MSG_TIME_OUT;
        if (message_wait && --message_wait == 0)
            message_again(message_after);
    } while (g.live[0].x < GONE);
    return MSG_OVER;
}

static void move_and_draw(uint8_t n)
{
    do {
        things_move(0);
        pass_draw();
    } while (--n);
}

/* The computer drives the player and the Terratron into the complex. */
static void station(void)
{
    thing_t *p = g.live, *c = g.live + 1, *t;
    uint16_t tone = 0x1080, y;
    uint8_t n;

    message_show(MSG_COMPUTER);
    show_event(EV_WARBLE, 0);
    p->frame = 0;
    p->dir = 0;
    p->spd = 1;
    g.anims[AN_PLAYER] = 0;
    for (t = g.live + FIRST_THING; t->x != END; ++t)
        if (t->spd)
            thing_burst(t);
    do
        move_and_draw(1);
    while (c->y < 0x1654);
    p->spd = 0;
    c->spd = 0;
    p->y = 0x164C;
    pass_draw();
    message_show(MSG_TRANSFORM);
    for (n = 0; n != 3; ++n) {
        move_and_draw(1);
        tone += 15;
        show_event(EV_BEEP, tone);
        move_and_draw(3);
        c->frame += 2;
    }
    tone += 15;
    show_event(EV_BEEP, tone);
    /* The two are one machine now, in two pictures. */
    p->frame = 0x70;
    c->frame = 0x60;
    tone += 15;
    show_event(EV_BEEP, tone);
    show_event(EV_WARBLE, 1);
    move_and_draw(1);
    message_show(MSG_COMPUTER);
    p->spd = 1;
    c->spd = 1;
    do
        move_and_draw(1);
    while (c->y < 0x175C);
    p->spd = 0;
    c->spd = 0;
    /* The zone of the complex, a step early. The machine stays where it is. */
    y = p->y;
    p->y = 0x176C;
    zone_enter();
    p->y = y;
    pass_draw();
    show_event(EV_WAIT, 1000);

    for (n = 0; n != 3; ++n) {
        g.live[2 + n].frame = 0x20;
        shot_life[n] = 0;
    }
    shot_range = 10;
    g.keys = KEY_FIRE;
    for (n = 72; n; --n) {
        if (n == 12)
            g.keys = 0;
        controls_apply();
        anims_step();
        things_move(2);
        pass_draw();
    }
    shot_range = 15;
    for (n = 0; n != 3; ++n)
        g.live[2 + n].frame = 0x18;
    show_event(EV_STATION, 0);
    for (n = g.energy + 50; n; --n) {
        score_add(10);
        show_event(EV_WAIT, 30);
    }
    show_event(EV_WAIT, 2000);
    show_event(EV_END_PAGE, 0);
}

void *rules_game(void)
{
    uint8_t n;

    aliens_as_before();
    for (;;) {
        game_start();
        message_show(MSG_TRANSPORT);
        show_event(EV_ENTER, 0);
        message_clear();
        n = game_play();
        if (n != MSG_NONE)
            break;
        station();
        if (!g.again) {
            g.again = 1;
            aliens_faster(1);
        }
    }
    message_low_show(n);
    hurt = 0;
    return 0;
}

/* The menu has the things of some zone behind it, and they move. */
void *rules_menu_start(void)
{
    uint8_t n;

    aliens_as_before();
    zones_new();
    for (n = 0; n != FIRST_THING; ++n)
        g.live[n].x = GONE;
    do
        n = ((uint8_t)rnd() & 31) + 1;
    while (n >= 29);
    g.live[0].y = 0x108 + n * (uint16_t)ZONE_LENGTH;
    zone_list();
    message_clear();
    message_after = MSG_NONE;
    message_wait = 0;
    blob_wait = 15;
    hop_wait = 10;
    return 0;
}

void *rules_menu_pass(void)
{
    ++g.seed;
    anims_step();
    things_move(0);
    pass_draw();
    blob_step();
    return 0;
}

/* At the end of a game: a better score is the new high score. */
void *rules_menu_score(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n)
        if (g.score[n] != g.high[n]) {
            if (g.score[n] > g.high[n])
                memcpy(g.high, g.score, 5);
            break;
        }
    memset(g.score, 0, 5);
    return 0;
}
