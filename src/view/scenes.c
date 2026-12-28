/* The report, the menu, the start of a game and its end. */
#include "dma/dma.h"
#include "view/view.h"

static void ground_unpack(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n)
        page_unpack(BANK_BASE, n, PAGE_GROUND + n);
}

static void enter_key(void)
{
    while (!KEY_ENTER_DOWN)
        ;
    while (KEY_ENTER_DOWN)
        ;
}

/* The loading screen stays for four seconds, or until ENTER. There is no
 * interrupt yet, so this counts the times that the beam passes a line. */
static void loading_wait(void)
{
    uint8_t n;

    for (n = 200; n && !KEY_ENTER_DOWN; --n) {
        while (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) != 200)
            ;
        while (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) == 200)
            ;
    }
    while (KEY_ENTER_DOWN)
        ;
}

/* The report of the original, until ENTER. Every load from the card is here:
 * after it, MMU2 is a window. */
void *view_start(void)
{
    uint8_t n, r;

    load_palette(SET_REPORT, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_THINGS, RPC_SELECT_SPRITES_PALETTE_0);
    pic_get(PIC_REPORT_SCREEN, &pic_now);
    to_bank = L2_B;
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU3(pic_now.page + n);
        ZXN_WRITE_MMU2((to_bank << 1) + n);
        for (r = 0; r != 32; ++r)
            sp_dma_copy(SP_PTR(WIN_FROM) + ((uint16_t)r << 8), SP_PTR(WIN_TO) + ((uint16_t)r << 8), 256);
    }
    ZXN_WRITE_MMU2(10);
    loading_wait();
    /* The second palette of Layer 2 has the report, the first the loading
     * screen, and then the game. view_menu goes back to it. */
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0x04);
    ZXN_WRITE_REG(REG_LAYER_2_RAM_PAGE, L2_B);
    shown_bank = L2_B;
    load_palette(SET_ROAD, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0x04);
    things_start();
    tiles_start();
    ground_unpack();
    panel_make();
    enter_key();
    sys_start();
    return 0;
}

static void all_fill(void)
{
    uint8_t y;

    for (y = 0; y != 192; ++y) {
        box_fill(0, y, 128, 1, y & 3 ? 0 : BLUE);
        box_fill(128, y, 128, 1, y & 3 ? 0 : BLUE);
    }
}

/* The name of the game, in pads: eight rows of 32 bits. */
static void logo_put(void)
{
    uint8_t row, n, k, bits = 0, y;
    uint16_t a = 0xA6CA;
    int16_t x;

    for (row = 0; row != 8; ++row) {
        k = row + (row >> 2);
        x = -20 + 8 * k;
        y = 107 + 4 * k;
        for (n = 0; n != 32; ++n, x += 8, y -= 4) {
            if (!(n & 7))
                bits = orig8(a++);
            if (bits & 0x80)
                pad_draw(x, y, 8, pad_logo);
            bits <<= 1;
        }
    }
}

/* Five more pads, by their addresses in the original's copy of the screen. */
static const uint16_t more_room[5] = { 0xE92A, 0xE434, 0xE239, 0xE1B8, 0xDF34 };
BANK_TABLE(uint16_t, more);

void *view_menu(void)
{
    uint8_t n;
    uint16_t a;

    screen_hidden();
    all_fill();
    logo_put();
    for (n = 0; n != 5; ++n) {
        a = more[n] - 0xD905;
        pad_draw((a & 31) << 3, a >> 5, 8, pad_logo);
    }
    text_small(0xA510);
    text_large(0xA5B1, GOLD);
    screen_show();
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0);
    things_new(0);
    /* There is no panel here, so nothing of it is drawn. */
    panel_quiet = 1;
    return 0;
}

void *view_menu_choice(uint8_t on)
{
    /* The blocks behind the numbers are 30 cells from each other. */
    uint16_t cell = 0x177 + 30 * (g.controls + 1);

    to_bank = shown_bank;
    box_fill((uint8_t)cell << 3, (cell >> 5 << 3) + 1, 7, 7, on ? GREY + 7 : PINK + 3);
    return 0;
}

void *view_enter(void)
{
    uint8_t n;

    panel_quiet = 0;
    for (n = 0; n != 2; ++n) {
        to_bank = n ? L2_B : L2_A;
        box_fill(0, 0, 128, ROAD_H, 0);
        box_fill(128, 0, 128, ROAD_H, 0);
    }
    panel_draw();
    view_panel();
    view_panel_hidden();
    screen_hidden();
    road_draw();
    time_wait(400);
    wipe(0);
    things_new(0);
    return 0;
}

void *view_zone(void)
{
    screen_hidden();
    road_draw();
    view_panel_hidden();
    screen_show();
    things_new(FIRST_THING);
    return 0;
}

/* The flash goes over everything, then the smoke lifts. */
void *view_station(void)
{
    sprites_hide();
    screen_hidden();
    box_fill(0, 0, 128, ROAD_H, GREY + 7);
    box_fill(128, 0, 128, ROAD_H, GREY + 7);
    wipe(1);
    screen_hidden();
    scene_draw(1);
    wipe(1);
    view_frame((void *)256);            /* the machine again */
    return 0;
}

void *view_end(void)
{
    sprites_hide();
    screen_hidden();
    box_fill(0, 0, 128, ROAD_H, 0);
    box_fill(128, 0, 128, ROAD_H, 0);
    wipe(0);
    for (to_bank = L2_A;; to_bank = L2_B) {
        text_small(0xAF30);
        text_large(0xAF92, STEEL);
        if (to_bank == L2_B)
            break;
    }
    return 0;
}
