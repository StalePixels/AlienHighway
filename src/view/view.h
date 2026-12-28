/* What the files of bank view share. */
#ifndef VIEW_H
#define VIEW_H

#include "game.h"
#include "bank.h"

/* The ramps of Layer 2, 8 colours each from dark to light, as in
 * tools/art/palette.py. */
#define GREY   0
#define ROAD   8
#define EARTH  16
#define STEEL  24
#define RED    32
#define GOLD   40
#define CYAN   48
#define GREEN  56
#define PINK   64
#define ICE    72
#define BLUE   80
#define AMBER  88

#define ROAD_H 144                      /* rows of the road. The panel is under them */

/* The place of a thing on the screen: the left edge, and its lowest row. */
#define PLACE_X(x, y) ((int16_t)((y) - zone_y) - (x) + 72)
#define PLACE_LOW(x, y) (134 - ((int16_t)((x) + (y) - zone_y) >> 1))
extern uint16_t zone_y, draw_y;

extern uint8_t to_bank, shown_bank;
uint8_t *pixel_at(uint8_t x, uint8_t y);        /* of to_bank, in MMU2 */
void screen_hidden(void);               /* to_bank is the one that is not shown */
void screen_show(void);                 /* and now it is shown */
void box_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);
void wipe(uint8_t noise);               /* the hidden road opens over the shown one */

/* blit.asm. Its arguments are in main memory. */
extern uint8_t *blit_to;
extern const uint8_t *blit_from;
extern uint8_t blit_n;
void tile_put(void);

/* Letters of 8 x 8, cut out of blocks of a ramp. */
void letter_small(uint8_t x, uint8_t y, uint8_t c, uint8_t ramp);
void letter_large(uint8_t x, uint8_t y, uint8_t c, uint8_t ramp);
uint16_t text_small(uint16_t a);        /* texts of the original, with their places */
uint16_t text_large(uint16_t a, uint8_t ramp);

void tiles_start(void);                 /* once */
void road_draw(void);                   /* the road of g.zone on the hidden screen */
void pad_draw(int16_t x, int16_t low, uint16_t thing, const uint8_t *colours);
extern const uint8_t *pad_logo;
void scene_draw(uint8_t ruin);          /* the industrial complex, or what is left */
void panel_make(void);                  /* once */
void panel_draw(void);                  /* the whole panel, on both screens */
extern uint8_t panel_quiet;             /* 1 in the menu: the panel is not there */
void panel_forget(void);                /* and all its parts are new */

void things_start(void);                /* once */
void things_new(uint8_t first);         /* from live[first] on, they are other things */

#endif
