/* The things that move, on hardware sprites.
 *
 * A picture is 24 x 24: four patterns of 16 x 16 with 4-bit pixels, and it
 * stands in their lower left corner. Pattern memory has 32 places for a
 * picture, more than the busiest zone shows. A new picture goes in a place that
 * neither this frame nor the one before uses, so it can be written at any time.
 */
#include "sprite/sprite.h"
#include "view/view.h"

#define PICTURES 60
#define PLACES   32
#define NONE     0xFF
#define SHOWN    32                     /* things in a frame */

BANK_ARRAY(uint8_t, place, PICTURES);   /* of a picture in pattern memory */
BANK_ARRAY(uint8_t, parts, PICTURES);   /* a bit for each pattern with something in it */
BANK_ARRAY(uint8_t, held, PLACES);
BANK_ARRAY(uint8_t, used, PLACES);
BANK_ARRAY(uint8_t, picture_of, 128);   /* by thing_t.frame + anims[], halved */
static uint8_t now_n = 2, hand;

/* The sprite palette of each picture, its colours as tools/art/sprites.py has
 * them, comes from the picture itself. */
BANK_ARRAY(uint8_t, group, PICTURES);

/* What a frame shows, the nearest first. Places are in pixels, and in half
 * rows. */
typedef struct {
    int16_t x, low;                     /* at the last pass */
    int8_t dx, dlow;                    /* and from there to this one */
    uint8_t picture, depth;
} shown_t;
static shown_t shown_room[SHOWN];
static shown_t *shown = shown_room;
static uint8_t shown_n;

/* Where each of live[] was at the last pass. */
BANK_ARRAY(uint8_t, was_x, FIRST_THING + NEAR_MAX);
BANK_ARRAY(uint16_t, was_y, FIRST_THING + NEAR_MAX);

void things_start(void)
{
    uint8_t n, r, c, a, b, k, page, v;
    const uint8_t *f;
    uint8_t *to;
    uint16_t at;

    for (n = 0; n != PICTURES; ++n)
        place[n] = NONE;
    for (n = 0; n != PLACES; ++n)
        held[n] = NONE;
    for (n = 0; n != 128; ++n) {
        at = orig8(0x8500 + n * 2) | (uint16_t)orig8(0x8501 + n * 2) << 8;
        picture_of[n] = (uint8_t)((at - 0xB6B0) / 0x90) - (at > 0xB8F0);
    }
    for (n = 0; n != PICTURES; ++n) {
        pic_get(PIC_THING_XB6B0 + n, &pic_now);
        page = PAGE_THINGS + (n >> 4);
        ZXN_WRITE_MMU2(page);
        ZXN_WRITE_MMU3(pic_now.page);
        to = SP_PTR(WIN_TO) + ((uint16_t)(n & 15) << 9);
        parts[n] = 0;
        for (k = 0; k != 4; ++k)
            for (r = 0; r != 16; ++r) {
                /* The upper patterns have 8 rows of the picture, the right
                 * ones 8 columns. */
                a = (k & 2 ? 8 : 248) + r;
                f = SP_PTR(WIN_FROM) + pic_now.off + (uint16_t)a * 48 + (k & 1 ? 40 : 24);
                for (c = 0; c != 16; c += 2) {
                    v = 0x33;
                    if (a < 24 && !(k & 1 && c >= 8)) {
                        b = *f++;
                        if (b != PIC_TRANSPARENT) {
                            group[n] = b & 0xF0;
                            parts[n] |= 1 << k;
                            v = b << 4 | 3;
                        }
                        b = *f++;
                        if (b != PIC_TRANSPARENT) {
                            group[n] = b & 0xF0;
                            parts[n] |= 1 << k;
                            v = (v & 0xF0) | (b & 15);
                        }
                    }
                    *to++ = v;
                }
            }
    }
}

static uint8_t place_of(uint8_t picture)
{
    uint8_t p = place[picture], tries;

    if (p == NONE) {
        tries = PLACES + 1;
        do {
            if (!--tries)
                return NONE;
            hand = (hand + 1) & (PLACES - 1);
        } while (used[hand] == now_n || used[hand] == (uint8_t)(now_n - 1));
        p = hand;
        if (held[p] != NONE)
            place[held[p]] = NONE;
        held[p] = picture;
        place[picture] = p;
        ZXN_WRITE_MMU3(PAGE_THINGS + (picture >> 4));
        /* The interrupt selects a sprite, and that moves the place to write. */
        while (sprites_ready)
            ;
        sp_spr_4bpp_pattern_upload(p << 2, 4, SP_PTR(WIN_FROM) + ((uint16_t)(picture & 15) << 9));
    }
    used[p] = now_n;
    return p;
}

void things_new(uint8_t first)
{
    for (; first != FIRST_THING + NEAR_MAX; ++first)
        was_x[first] = GONE;
}

void *view_pass(void)
{
    const thing_t *t = g.live;
    shown_t *s, *to;
    shown_t new;
    uint8_t n, a, x0;
    uint16_t y0;
    int16_t d, low;

    shown_n = 0;
    for (n = 0; t->x != END; ++t, ++n) {
        x0 = was_x[n];
        y0 = was_y[n];
        was_x[n] = t->x;
        was_y[n] = t->y;
        if (t->x == GONE || t->type == T_PIT || t->type == T_GATE || (uint16_t)(t->y - draw_y) >= 0x100)
            continue;
        a = g.anims[t->anim];
        if (t->type == T_RISER && !a)
            continue;                   /* it is flat, and a part of the road */
        if (shown_n == SHOWN)
            break;
        new.picture = picture_of[(uint8_t)(t->frame + a) >> 1];
        new.depth = (uint8_t)((uint16_t)(t->y - draw_y) >> 1) + (t->x >> 1);
        new.x = PLACE_X(t->x, t->y);
        low = 268 - (int16_t)(t->x + t->y - zone_y);
        if (t->frame == 0x60)
            low += 2;                   /* the front half of the machine */
        new.dx = 0;
        new.dlow = 0;
        if (x0 != GONE) {
            /* A thing that jumps is another thing in the same place. */
            d = (int16_t)(t->y - y0) - (t->x - x0);
            if (d > -40 && d < 40) {
                new.dx = (int8_t)d;
                d = (int16_t)(t->y - y0) + (t->x - x0);
                new.dlow = (int8_t)-d;
            }
        }
        new.x -= new.dx;
        new.low = low - new.dlow;
        /* The nearest first, and of two that are as near the first one. */
        s = shown + shown_n;
        while (s != shown && (s - 1)->depth > new.depth) {
            to = s;
            --s;
            *to = *s;
        }
        *s = new;
        ++shown_n;
    }
    view_panel();
    return 0;
}

/* Sends one frame. */
void *view_frame(void *arg)
{
    uint16_t part = (uint16_t)arg;
    const shown_t *s = shown;
    uint8_t *to;
    uint8_t n, k, p, count = 0, bits, y, pal;
    int16_t x, top, tx;
    static uint8_t last;

    while (sprites_ready)
        ;
    ++now_n;
    to = sprite_bytes;
    for (n = shown_n; n; --n, ++s) {
        x = s->x;
        top = s->low;
        if (part >= 256) {
            x += s->dx;
            top += s->dlow;
        } else {
            x += (int16_t)(s->dx * (int16_t)part) >> 8;
            top += (int16_t)(s->dlow * (int16_t)part) >> 8;
        }
        /* To the display's pixels: 32 for the border, and the picture's rows
         * are the lowest 24 of 32. */
        x += 32;
        top = (top >> 1) + 32 - 31;
        if (x <= 8 || x >= 288 || top >= 176 || top < -31)
            continue;
        p = place_of(s->picture);
        if (p == NONE)
            continue;
        p <<= 2;
        bits = parts[s->picture];
        pal = group[s->picture];
        for (k = 0; k != 4; ++k, ++p, bits >>= 1) {
            if (!(bits & 1) || count == SPRITES_MAX)
                continue;
            tx = k & 1 ? x + 16 : x;
            y = (uint8_t)top + (k & 2 ? 16 : 0);
            if (top < 0 && !(k & 2))
                continue;
            *to++ = (uint8_t)tx;
            *to++ = y;
            *to++ = pal | (uint8_t)((uint16_t)tx >> 8 & 1);
            *to++ = 0xC0 | p >> 1;
            *to++ = 0x80 | (p & 1) << 6;
            ++count;
        }
    }
    n = count;
    while (count < last) {
        *to++ = 0;
        *to++ = 0;
        *to++ = 0;
        *to++ = 0x40;
        *to++ = 0;
        ++count;
    }
    last = n;
    sprite_n = count;
    sprites_ready = 1;
    return 0;
}
