/* The panel, and the pictures that the original packs or draws with commands.
 *
 * For each of these, the bits of the original are made in page 36 first. Then
 * our picture is unpacked, and each pixel is XORed with 0xFF where the
 * original's is set: see tools/art/scenes.py. */
#include <string.h>

#include "dma/dma.h"
#include "view/view.h"

#define PAGE_BITS 36
#define BITS      SP_PTR(WIN_TO)
#define PANEL_Y   144

/* rows of 32 bytes of bits from `from`, over the picture from row 0 of `page`. */
static void bits_over(uint16_t from, uint8_t page, uint8_t rows)
{
    uint8_t line[32];
    uint8_t r, n, k, v;
    uint8_t *p;

    for (r = 0; r != rows; ++r) {
        ZXN_WRITE_MMU2(PAGE_BITS);
        memcpy(line, BITS + from, 32);
        from += 32;
        ZXN_WRITE_MMU2(page + (r >> 5));
        p = BITS + ((uint16_t)(r & 31) << 8);
        for (n = 0; n != 32; ++n) {
            v = line[n];
            if (!v) {
                p += 8;
                continue;
            }
            for (k = 8; k; --k, v <<= 1, ++p)
                if (v & 0x80)
                    *p ^= 0xFF;
        }
    }
}

/* ---- the panel ---- */

void panel_make(void)
{
    uint16_t a = 0xB42E;
    uint8_t row, left, n, v;
    uint8_t *to;

    page_unpack(BANK_BASE, 5, PAGE_PANEL);
    page_unpack(BANK_BASE, 6, PAGE_PANEL + 1);
    ZXN_WRITE_MMU2(PAGE_BITS);
    memset(BITS, 0, 48 * 32);
    to = BITS + 7 * 32;
    /* 35 rows: up to 0x3F bytes as they are, up to 0x3F zeros, or bytes of
     * 0xFF. */
    for (row = 35; row; --row)
        for (left = 32; left; left -= n) {
            v = orig8(a++);
            n = v & 0x3F;
            if (v < 0x40) {
                for (v = n; v; --v)
                    *to++ = orig8(a++);
            } else {
                memset(to, v & 0x80 ? 0xFF : 0, n);
                to += n;
            }
        }
    bits_over(0, PAGE_PANEL, 48);
}

uint8_t panel_quiet;

/* What the panel shows, on each of the two screens. */
typedef struct {
    uint8_t message, number, energy, time, cells;
    uint8_t score[5], high[5];
} shows_t;
static shows_t shows_room[2];
static shows_t *shows = shows_room;

void panel_forget(void)
{
    memset(shows, 0xFF, 2 * sizeof(shows_t));   /* 0xFF is MSG_NONE too */
}

/* A part of the finished panel, on to_bank. */
static void panel_part(uint8_t x, uint8_t y, uint16_t w, uint8_t h)
{
    uint8_t *to;

    for (; h; --h, ++y) {
        to = pixel_at(x, PANEL_Y + y);
        ZXN_WRITE_MMU3(PAGE_PANEL + (y >> 5));
        sp_dma_copy(SP_PTR(WIN_FROM) + ((uint16_t)(y & 31) << 8) + x, to, w);
    }
}

void panel_draw(void)
{
    to_bank = L2_A;
    panel_part(0, 0, 256, 48);
    to_bank = L2_B;
    panel_part(0, 0, 256, 48);
    panel_forget();
}

static void message_put(void)
{
    uint16_t a;
    uint8_t n, c, x = 56;

    panel_part(56, 8, 128, 16);
    if (g.message == MSG_NONE)
        return;
    a = 0xAD87 + g.message * 17;
    for (n = 0; n != 16; ++n, x += 8) {
        c = orig8(a++);
        if (g.message == MSG_ZONE2) {
            if (n == 10)
                c = g.message_zone / 10;
            else if (n == 11)
                c = g.message_zone % 10;
        } else if (g.message == MSG_ZONE1 && n == 10)
            c = g.message_zone;
        letter_large(x, 152, c, CYAN);
    }
}

/* Digits are numbers plus 1. 0 is a block with nothing cut out of it. */
static void digits_put(uint8_t x, const uint8_t *d)
{
    uint8_t n, r, k, bits;
    uint8_t *p;

    for (n = 0; n != 5; ++n, x += 8, ++d)
        for (r = 0; r != 5; ++r) {
            bits = orig8(0x9DB5 + *d * 5 + r);
            p = pixel_at(x, 177 + r);
            for (k = 8; k; --k, bits <<= 1)
                *p++ = bits & 0x80 ? GOLD + 7 - r : GOLD;
        }
}

/* A row for each unit. Only the rows that change: all of them when the bar
 * turns red, or back. */
static void energy_put(uint8_t old)
{
    uint8_t n, last = 21;

    n = 0;
    if (old <= 21 && (old < 5) == (g.energy < 5)) {
        n = old < g.energy ? old : g.energy;
        last = old < g.energy ? g.energy : old;
    }
    for (; n != last; ++n)
        box_fill(36, 182 - n, 10, 1, n >= g.energy ? 0 : g.energy < 5 ? RED + 5 : PINK + 3 + (n >> 3) + (n & 1));
}

static void time_put(void)
{
    uint8_t n, c;

    for (n = 0; n != 14; ++n) {
        c = n < 4 ? RED + 4 : GREEN + 4;
        box_fill(193 + n * 4, 161, 3, 3, n < g.time ? c + 2 : STEEL);
        box_fill(193 + n * 4, 164, 3, 4, n < g.time ? c : STEEL);
    }
}

static void cells_put(void)
{
    uint8_t n, r, k, bits, x = 192;
    uint8_t *p;

    for (n = 0; n != 7; ++n, x += 8)
        for (r = 0; r != 8; ++r) {
            bits = orig8((n < g.cells ? 0x9A47 : 0x9A3F) + r);
            p = pixel_at(x, 176 + r);
            for (k = 8; k; --k, bits <<= 1, ++p)
                if (bits & 0x80)
                    *p = n < g.cells ? GOLD + 7 - (r >> 1) : CYAN + 4;
        }
}

/* Draws what changed on the screen of a bank. */
static void panel_on(uint8_t bank)
{
    shows_t *s = bank == L2_A ? shows : shows + 1;
    uint8_t old = to_bank;

    if (panel_quiet)
        return;
    to_bank = bank;
    if (g.message != s->message || (g.message != MSG_NONE && g.message_zone != s->number)) {
        message_put();
        s->message = g.message;
        s->number = g.message_zone;
    }
    if (g.energy != s->energy) {
        energy_put(s->energy);
        s->energy = g.energy;
    }
    if (g.time != s->time) {
        time_put();
        s->time = g.time;
    }
    if (g.cells != s->cells) {
        cells_put();
        s->cells = g.cells;
    }
    if (memcmp(g.score, s->score, 5)) {
        digits_put(72, g.score);
        memcpy(s->score, g.score, 5);
    }
    if (memcmp(g.high, s->high, 5)) {
        digits_put(136, g.high);
        memcpy(s->high, g.high, 5);
    }
    to_bank = old;
}

void *view_panel(void)
{
    panel_on(shown_bank);
    return 0;
}

void *view_panel_hidden(void)
{
    panel_on(L2_A + L2_B - shown_bank);
    return 0;
}

/* ---- the industrial complex ----
 *
 * The bits start at row -24 of the picture: some parts are higher than it. In
 * the original the first row of the picture is at 0xD905, so these are its
 * addresses less 0xD605. */
#define FIRST_ROW (24 * 32)
#define PLACE(a)  ((uint16_t)((a) - 0xD905 + FIRST_ROW))

static uint8_t strip_room[24];
static uint8_t *strip = strip_room;

static void strip_take(uint16_t a, uint8_t n)
{
    uint8_t k;

    for (k = 0; k != n; ++k)
        strip[k] = orig8(a + k);
}

static void eight_put(uint16_t at, uint16_t from)
{
    uint8_t k;
    uint8_t *p = BITS + at;

    for (k = 0; k != 8; ++k, p += 32)
        *p = orig8(from + k);
}

/* A row of columns: the wall of a pit, or its edge. Seven go up to the right or
 * down, and the ones after them the other way. */
static void columns_put(uint16_t item, uint8_t wall)
{
    uint8_t n = orig8(item), last = orig8(item + 1), k, left;
    uint16_t at = PLACE(orig8(item + 2) | (uint16_t)orig8(item + 3) << 8);
    uint8_t *p;

    if (last == 0xFF)
        return;
    for (;;) {
        left = n < 7;
        if (wall)
            strip_take(left ? 0xAC6F : 0xAC83, 20);
        else
            strip_take(left ? 0xAC67 : 0xAC5F, 8);
        p = BITS + at;
        for (k = 0; k != 20; ++k, p += 32)
            *p = wall ? strip[k] : k < 4 ? (*p & strip[k * 2]) | strip[k * 2 + 1] : 0;
        at += left == wall ? (uint16_t)-127 : 129;
        if (++n == last || n == 14)
            return;
        if (n == 7)
            at += wall ? 128 : (uint16_t)-128;
    }
}

static void towers_put(uint16_t item, uint8_t wide)
{
    uint8_t n, k;
    uint16_t from;
    uint8_t *p;

    while ((n = orig8(item)) != 0) {
        p = BITS + PLACE(orig8(item + 1) | (uint16_t)orig8(item + 2) << 8);
        from = orig8(item + 3) | (uint16_t)orig8(item + 4) << 8;
        for (n <<= 3; n; --n, p += 32)
            for (k = 0; k != wide; ++k)
                p[k] = orig8(from++);
        item += 5;
    }
}

void scene_draw(uint8_t ruin)
{
    uint16_t a, at;
    uint8_t n, k, count;

    ZXN_WRITE_MMU2(PAGE_BITS);
    memset(BITS, 0, 8192);
    for (a = 0xAC0D; orig8(a + 1) != 0xFE; a += 8) {
        columns_put(a, 1);
        columns_put(a + 4, 0);
    }
    at = PLACE(0xE505);
    count = 1;
    for (n = 6; n; --n, at += 256) {
        for (k = 0; k != count; ++k) {
            eight_put(at + 2 * k, 0x6808);
            eight_put(at + 2 * k + 1, 0x6800);
        }
        if (count != 5)
            ++count;
    }
    if (!ruin) {
        towers_put(0xA301, 6);
        towers_put(0xA31B, 3);
    }
    eight_put(PLACE(0xE90E), 0x6800);
    eight_put(PLACE(0xE90F), 0x6878);
    eight_put(PLACE(0xEA0D), 0x6878);
    eight_put(PLACE(0xEA0E), 0x6860);
    eight_put(PLACE(0xEA0F), 0x6AE8);
    at = PLACE(0xE405);
    for (n = 5; n; --n, at += 0x102) {
        eight_put(at, 0xA356);
        eight_put(at + 1, 0xA34E);
    }
    eight_put(PLACE(0xE405), 0xA35E);
    /* The panel's first 16 rows are in the same page as the last of these. */
    for (n = 0; n != 5; ++n)
        page_unpack(BANK_LATE, n + (ruin ? 5 : 0), (to_bank << 1) + n);
    bits_over(FIRST_ROW, to_bank << 1, ROAD_H);
}
