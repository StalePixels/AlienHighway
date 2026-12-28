/* What the parts of the program share: the pages, main memory, and the calls
 * into the banks. The rules are in rules/rules.h. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- pages above 23 --------------------------------------------------------
 *
 * 18 to 23    one screen of Layer 2 (bank 9)
 * 24 to 27    free
 * 28, 29      SPO/OGE: where the files are on the card
 * 32, 33      bank rules (16)
 * 34, 35      bank view (17)
 * 36          bits of a picture of the original, while one is made
 * 37 to 39    free
 * 40 to 42    SPO/OGE: pages boot and disk, and the index of the pictures
 * 44 to 47    banks base and late (22, 23): our own pictures, packed
 * 48 to 52    the original from 0x5B00, group game
 * 53 to 69    the finished pictures of group game
 * 70 to 73    the things as patterns of sprites
 * 74 to 78    the ground, 144 rows
 * 79, 80      the finished panel, 48 rows
 * 82 to 87    the other screen of Layer 2 (bank 41). A new picture of the road is
 *             drawn on the one that is not shown
 */
#define BANK_RULES    16
#define BANK_VIEW     17
#define BANK_BASE     22
#define BANK_LATE     23
#define PAGE_THINGS   70
#define PAGE_GROUND   74
#define PAGE_PANEL    79
#define L2_A          9             /* 16K banks */
#define L2_B          41

/* MMU2 and MMU3 are windows. A function that uses one maps it first, and
 * nothing expects to find it as it was. */
#define WIN_TO        0x4000        /* MMU2: what is written */
#define WIN_FROM      0x6000        /* MMU3: what is read */

/* An address of the original: its page, and where it is when MMU3 has that. */
#define ORIG_FIRST    0x5B00
#define ORIG_PAGE(a)  ((uint8_t)(DATA_GAME + (((a) - ORIG_FIRST) >> 13)))
#define ORIG_PTR(a)   SP_PTR(WIN_FROM + (((a) - ORIG_FIRST) & 0x1FFF))
uint8_t orig8(uint16_t a);
extern pic_t pic_now;               /* for pic_get, which writes to main memory only */

/* --- main memory: sys.c ----------------------------------------------------*/

void sys_start(void);
extern volatile uint8_t ticks;      /* frame interrupts */
extern uint8_t hz60;
void tick_wait(void);               /* for the next frame interrupt */
void time_wait(uint16_t ms);

/* Sprites for the next interrupt: 5 bytes each. Fill them, set sprite_n, then
 * sprites_ready. */
#define SPRITES_MAX   128
extern uint8_t sprite_bytes[SPRITES_MAX * 5];
extern volatile uint8_t sprite_n, sprites_ready;
void sprites_hide(void);

uint8_t row_read(uint8_t high);     /* the keys that are down in rows of port 0xFE */
#define KEY_ENTER_DOWN  (row_read(0xBF) & 1)

/* Unpacks page n of bank base or late to a page of RAM. */
void page_unpack(uint8_t bank, uint8_t n, uint8_t page);

/* Sound. Each returns at once, unless it is longer than the ring. */
void sound_pass(uint8_t what);      /* SND_* */
void sound_tones(uint16_t hl);
void sound_warble(void);
void sound_noise(uint8_t d);        /* a step of the wipe at the end */

/* --- bank view -------------------------------------------------------------*/

void *view_start(void);             /* once, when the pictures are in RAM */
void *view_menu(void);              /* the menu, with nothing that moves */
void *view_menu_choice(uint8_t on); /* the mark of the controls: bright or not */
void *view_enter(void);             /* the first picture of a game opens */
void *view_zone(void);              /* the road of g.zone */
void *view_pass(void);              /* the state after a pass is what to show */
void *view_frame(void *part);       /* the things, `part` of 256 of the way to that state */
void *view_station(void);           /* the flash, and what is left */
void *view_end(void);               /* the texts of the end */
void *view_panel(void);             /* what changed on the panel, on the screen that shows */
void *view_panel_hidden(void);      /* and on the other one, a frame later */

#endif
