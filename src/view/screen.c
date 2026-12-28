/* Layer 2: two screens of 256 x 192, letters, and the wipe. */
#include "dma/dma.h"
#include "view/view.h"

uint8_t to_bank = L2_B, shown_bank = L2_A;

uint8_t *pixel_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU2((to_bank << 1) + (y >> 5));
    return SP_PTR(WIN_TO) + ((uint16_t)(y & 31) << 8 | x);
}

void screen_hidden(void) { to_bank = L2_A + L2_B - shown_bank; }

void screen_show(void)
{
    shown_bank = to_bank;
    tick_wait();
    ZXN_WRITE_REG(REG_LAYER_2_RAM_PAGE, to_bank);
}

/* Maps a row of a screen in MMU3 and the same one of to_bank in MMU2. */
static uint16_t rows_map(uint8_t from_bank, uint8_t y)
{
    ZXN_WRITE_MMU3((from_bank << 1) + (y >> 5));
    ZXN_WRITE_MMU2((to_bank << 1) + (y >> 5));
    return (uint16_t)(y & 31) << 8;
}

void box_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t *p;
    uint8_t n;

    for (; h; --h, ++y) {
        p = pixel_at(x, y);
        for (n = w; n; --n)
            *p++ = colour;
    }
}

static void row_open(uint8_t from_bank, uint8_t y, uint8_t x, uint16_t n)
{
    uint16_t at = rows_map(from_bank, y) + x;

    sp_dma_copy(SP_PTR(WIN_FROM) + at, SP_PTR(WIN_TO) + at, n);
}

/* A box opens from the middle, two rows and columns on each side for a frame.
 * At its end the two screens have the same road. */
void wipe(uint8_t noise)
{
    uint8_t from = L2_A + L2_B - shown_bank, k, y, x, d = 30;

    to_bank = shown_bank;
    for (k = 0; k != 72; k += 2) {
        x = 71 - k > 0 ? (uint8_t)((71 - k) * 9 / 10) & 0xFE : 0;
        for (y = 71 - k - 1; y != (uint8_t)(73 + k); ++y) {
            if (y < 71 - k + 1 || y >= 71 + k)
                row_open(from, y, x, 256 - 2 * (uint16_t)x);
            else {
                row_open(from, y, x, 4);
                row_open(from, y, 252 - x, 4);
            }
        }
        if (noise) {
            sound_noise(d);
            d += 4;
        }
        tick_wait();
    }
    for (y = 0; y != ROAD_H; ++y)
        row_open(from, y, 0, 256);
}

/* ---- letters ---- */

/* A letter of the original has five rows, set where the block shows. One row
 * more is over it and one under it, and both are whole. */
static uint8_t glyph_room[7];
static uint8_t *glyph = glyph_room;

static void glyph_take(uint8_t c)
{
    const uint8_t *f;
    uint8_t n;

    c &= 63;
    ZXN_WRITE_MMU3(ORIG_PAGE(0x5B00));
    f = ORIG_PTR(0x5B00) + c * 5;
    glyph[0] = glyph[6] = 0x7F;
    for (n = 1; n != 6; ++n)
        glyph[n] = *f++;
}

static void letter_row(uint8_t x, uint8_t y, uint8_t bits, uint8_t ink, uint8_t paper)
{
    uint8_t *p = pixel_at(x, y);
    uint8_t n;

    for (n = 8; n; --n, bits <<= 1)
        *p++ = bits & 0x80 ? ink : paper;
}

static const uint8_t shine_room[14] = { 5, 7, 6, 6, 6, 5, 5, 5, 5, 4, 4, 4, 3, 3 };
BANK_TABLE(uint8_t, shine);

void letter_small(uint8_t x, uint8_t y, uint8_t c, uint8_t ramp)
{
    uint8_t n;

    glyph_take(c);
    for (n = 0; n != 7; ++n)
        letter_row(x, y + 1 + n, glyph[n], ramp + shine[n * 2], ramp);
}

void letter_large(uint8_t x, uint8_t y, uint8_t c, uint8_t ramp)
{
    uint8_t n;

    glyph_take(c);
    for (n = 0; n != 14; ++n)
        letter_row(x, y + 2 + n, glyph[n >> 1], ramp + shine[n], ramp);
}

static uint8_t place_x(uint8_t low) { return low << 3; }
static uint8_t place_y(uint8_t high, uint8_t low) { return ((high & 0x18) << 3) | ((low & 0xE0) >> 2); }

/* A text has its address on the Spectrum's screen, high byte first, and the
 * high byte of the place of its colours. 0xFF ends a line, 0xFE the last one.
 * Bits 6 and 7 of a letter are its colour. */
uint16_t text_small(uint16_t a)
{
    uint8_t x, y, c, ramp;

    for (;;) {
        y = place_y(orig8(a), orig8(a + 1));
        x = place_x(orig8(a + 1));
        a += 3;
        while ((c = orig8(a++)) < 0xFE) {
            ramp = c & 0x40 ? c & 0x80 ? GREY : STEEL : c & 0x80 ? PINK : GOLD;
            letter_small(x, y, c, ramp);
            x += 8;
        }
        if (c == 0xFE)
            return a;
    }
}

uint16_t text_large(uint16_t a, uint8_t ramp)
{
    uint8_t x, y, c;

    for (;;) {
        y = place_y(orig8(a), orig8(a + 1));
        x = place_x(orig8(a + 1));
        a += 2;
        while ((c = orig8(a++)) < 0xFE) {
            letter_large(x, y, c, (c & 63) == 10 ? RED : ramp);
            x += 8;
        }
        if (c == 0xFE)
            return a;
    }
}
