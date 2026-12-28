/* Start-up, then the game: the menu, and what the rules ask for. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game.h"

#define VIEW    SP_BANK16(BANK_VIEW)
#define RULES   SP_BANK16(BANK_RULES)
#define FN_N    (sp_far16_u8_fn_t)

/* The time since the last pass, in 256 T-states of the original. A frame of
 * 1/50 second has 273, one of 1/60 second 227.5. */
static uint16_t elapsed;

/* A pass of the rules is over. The things go to their new places in the time
 * that the original takes for it, with a picture in each video frame. */
void show_pass(void)
{
    uint16_t part, n = g.ticks;

    sound_pass(g.sounds);
    sp_far16(view_pass, VIEW);
    do {
        elapsed += hz60 ? 227 + (ticks & 1) : 273;
        part = elapsed >= n ? 256 : (uint16_t)(((uint32_t)elapsed << 8) / n);
        sp_far16_ptr(view_frame, (void *)part, VIEW);
        tick_wait();
        sp_far16(view_panel_hidden, VIEW);
    } while (elapsed < n);
    elapsed -= n;
}

static void enter_wait(void)
{
    while (KEY_ENTER_DOWN)
        tick_wait();
    while (!KEY_ENTER_DOWN)
        tick_wait();
    while (KEY_ENTER_DOWN)
        tick_wait();
}

void show_event(uint8_t what, uint16_t arg)
{
    switch (what) {
    case EV_ZONE:
        sp_far16(view_zone, VIEW);
        break;
    case EV_ENTER:
        sp_far16(view_enter, VIEW);
        elapsed = 0;
        break;
    case EV_PAUSE:
        sp_far16(view_panel, VIEW);
        enter_wait();
        break;
    case EV_BEEP:
        sound_tones(arg);
        break;
    case EV_WARBLE:
        sp_far16(view_panel, VIEW);
        sound_warble();
        break;
    case EV_STATION:
        sp_far16(view_station, VIEW);
        break;
    case EV_WAIT:
        sp_far16(view_panel, VIEW);
        time_wait(arg);
        break;
    case EV_END_PAGE:
        sp_far16(view_end, VIEW);
        enter_wait();
        break;
    }
}

static void menu(void)
{
    uint8_t k, n = 0;

    sp_far16(rules_menu_start, RULES);
    sp_far16(view_menu, VIEW);
    elapsed = 0;
    for (;;) {
        sp_far16(rules_menu_pass, RULES);
        sp_far16_u8(FN_N view_menu_choice, (++n & 7) < 4, VIEW);
        k = row_read(0xF7);
        if (k & 0x10)
            break;
        if (k & 0x0F) {
            sp_far16_u8(FN_N view_menu_choice, 0, VIEW);
            g.controls = k & 1 ? 0 : k & 2 ? 1 : k & 4 ? 2 : 3;
        }
    }
    sprites_hide();
    sound_tones(0x54A0);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_GAME);
    sp_far16(rules_load, RULES);
    sp_far16(view_start, VIEW);
    for (;;) {
        menu();
        sp_far16(rules_game, RULES);
        sprites_hide();
        sound_tones(0xC801);
        time_wait(2400);
        sp_far16(rules_menu_score, RULES);
    }
}
