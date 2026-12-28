/* The road: the ground, which is ours, under the characters of the original. */
#include <string.h>

#include "dma/dma.h"
#include "view/view.h"

#define ROWS  18
#define PLAIN 0xFF                      /* a cell with no character: only the road */

BANK_ARRAY(uint8_t, cells, ROWS * 32);
static uint8_t tiles_page_room[2];
static uint8_t *tiles_page = tiles_page_room;
static uint16_t tiles_off_room[2];
static uint16_t *tiles_off = tiles_off_room;

/* The characters of a zone. Its picture is made of upright strips: 24 that
 * hang from the top, each second one shorter by one, then 24 that stand on the
 * lowest row, each second one longer. */
static void cells_take(uint8_t zone)
{
    const uint8_t *at, *s;
    uint8_t *to;
    uint8_t col, n, count;

    memset(cells, PLAIN, ROWS * 32);
    ZXN_WRITE_MMU3(ORIG_PAGE(0x5C00));
    at = ORIG_PTR(0x61D0) + zone * 48;
    for (col = 0; col != 24; ++col) {
        count = 12 - (col >> 1);
        s = ORIG_PTR(0x5C00) + *at++ * 12 + 12 - count;
        to = cells + col;
        for (n = count; n; --n, to += 32)
            *to = *s++;
    }
    for (col = 0; col != 24; ++col) {
        count = (col >> 1) + 1;
        s = ORIG_PTR(0x5C00) + *at++ * 12;
        to = cells + (ROWS - count) * 32 + 8 + col;
        for (n = count; n; --n, to += 32)
            *to = *s++;
    }
}

static void ground_put(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n) {
        ZXN_WRITE_MMU3(PAGE_GROUND + n);
        ZXN_WRITE_MMU2((to_bank << 1) + n);
        sp_dma_copy(SP_PTR(WIN_FROM), SP_PTR(WIN_TO), n == 4 ? 4096 : 8192);
    }
}

static void cell_put(uint8_t x, uint8_t y, uint8_t c, uint8_t first, uint8_t rows)
{
    uint8_t high = c >> 7;

    blit_to = pixel_at(x, y);
    ZXN_WRITE_MMU3(tiles_page[high]);
    blit_from = SP_PTR(WIN_FROM) + tiles_off[high] + ((uint16_t)(c & 127) << 6) + first * 8;
    blit_n = rows;
    tile_put();
}

/* Five steps of a line across the road. */
static void line_put(uint8_t x, uint8_t y)
{
    uint8_t n;

    for (n = 0; n != 10; ++n, x += 8, y += 4)
        if (cells[(uint16_t)(y >> 3) * 32 + (x >> 3)] == PLAIN)
            cell_put(x, y, 2, n & 1 ? 4 : 0, 4);
}

/* A picture of a thing, as part of the road: a hole, or a riser that is down. */
void pad_draw(int16_t x, int16_t low, uint16_t thing, const uint8_t *colours)
{
    const uint8_t *f;
    uint8_t *t;
    uint8_t r, c, v, first, last;
    int16_t y = low - 23;

    if (x <= -24 || x >= 256)
        return;
    pic_get(PIC_THING_XB6B0 + thing, &pic_now);
    for (r = 0; r != 24; ++r, ++y) {
        if (y < 0 || y >= ROAD_H)
            continue;
        /* The part of the row that is on the screen. */
        first = x < 0 ? (uint8_t)-x : 0;
        last = x > 232 ? (uint8_t)(256 - x) : 24;
        t = pixel_at((uint8_t)(x + first), (uint8_t)y);
        ZXN_WRITE_MMU3(pic_now.page);
        f = SP_PTR(WIN_FROM) + pic_now.off + r * 48 + 24 + first;
        for (c = first; c < last; ++c, ++t) {
            v = *f++;
            if (v != PIC_TRANSPARENT)
                *t = colours[v & 15];
        }
    }
}

/* By the colour of the sprite: 0 the edge, 4 to 9 from dark to light. */
static const uint8_t hole_room[16] = { STEEL + 4, 0, 0, 0, 0, 0, 0, ROAD, ROAD, EARTH + 1, 0, 0, 0, 0, 0, 0 };
static const uint8_t riser_room[16] = { STEEL, 0, 0, 0, STEEL + 1, STEEL + 2, STEEL + 3, CYAN + 4, CYAN + 5, CYAN + 6, 0, 0, 0, 0, 0, 0 };
static const uint8_t logo_room[16] = { CYAN + 1, 0, 0, 0, CYAN + 2, CYAN + 3, CYAN + 4, CYAN + 5, CYAN + 6, CYAN + 7, 0, 0, 0, 0, 0, 0 };
static const uint8_t *hole = hole_room, *riser = riser_room;
const uint8_t *pad_logo = logo_room;

/* The pictures of things have numbers in the order of their addresses. One of
 * the original's is not there: nothing shows it. */
#define THING(a) (((a) - 0xB6B0) / 0x90 - ((a) > 0xB8F0))

static void pads_put(void)
{
    const thing_t *t;

    for (t = g.live + FIRST_THING; t->x != END; ++t) {
        if (t->x == GONE || (uint16_t)(t->y - draw_y) >= 0x100)
            continue;
        if (t->type == T_PIT)
            pad_draw(PLACE_X(t->x, t->y), PLACE_LOW(t->x, t->y), THING(0xBBC0), hole);
        else if (t->type == T_RISER)
            pad_draw(PLACE_X(t->x, t->y), PLACE_LOW(t->x, t->y), THING(0xC4C0), riser);
    }
}

/* The road ends in a corner, in the zone before the complex. */
static void corner_put(void)
{
    uint8_t x = 176, y, n;
    uint8_t *p;

    do {
        y = (x - 176) >> 1;
        for (n = 0; n != y; ++n)
            *pixel_at(x, n) = EARTH + 1;
        p = pixel_at(x, y);
        *p = STEEL + 7;
    } while (++x);
}

void road_draw(void)
{
    uint8_t zone = g.zone < 32 ? g.zone : 32, row, col, c;
    uint8_t *at = cells;

    if (g.zone >= 34) {
        scene_draw(0);
        return;
    }
    ground_put();
    cells_take(zone);
    if (g.zone == 33)
        for (row = 0; row != 6; ++row)
            memset(cells + row * 32 + 22, PLAIN, 10);
    for (row = 0; row != ROWS; ++row)
        for (col = 0; col != 32; ++col) {
            c = *at++;
            if (c == PLAIN)
                c = col & 1 ^ 1;
            cell_put(col << 3, row << 3, c, 0, 8);
        }
    if (g.zone < 33)
        line_put(176, 8);
    line_put(0, 96);
    if (g.zone == 33)
        corner_put();
    pads_put();
}

void tiles_start(void)
{

    pic_get(PIC_TILES_LOW, &pic_now);
    tiles_page[0] = pic_now.page;
    tiles_off[0] = pic_now.off;
    pic_get(PIC_TILES_HIGH, &pic_now);
    tiles_page[1] = pic_now.page;
    tiles_off[1] = pic_now.off;
}
