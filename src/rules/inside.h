/* What the files of bank rules share. */
#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

#include "rules/rules.h"
#include "bank.h"

#ifdef HOST
void show_pass(void);
void show_event(uint8_t what, uint16_t arg);
uint8_t ask_keys(void);
#endif

/* A thing of the original's table: where it starts. zone_first[z] is the
 * number of the first one of zone z of the tape. */
typedef struct {
    uint8_t x, y;
} start_t;

extern start_t *starts;                 /* THINGS of them */
extern uint8_t zone_first[ZONES + 1];
extern thing_t things[THINGS];          /* all zones, as the last visit left them */
extern int8_t *steps;                   /* the original's table of moves, 256 bytes */
extern uint8_t blob_dirs[16], slides[16], damage[5], points[4];
extern uint8_t frames0[11], frames1[11]; /* the first picture of each type, and of type + 0x10 */

/* State that only the rules use. */
extern uint16_t zone_y, near_y, draw_y;
extern uint8_t hop_wait, blob_wait, blob_way;
extern uint8_t stun, hurt, too_near, last_push;
extern uint8_t speed_wait, turn_wait, fire_wait, shot_life[3], shot_range;
extern uint8_t message_low, message_kept, message_after, message_wait;
extern uint8_t swing4_wait, swing3_wait;
extern int8_t swing4_by, swing3_by;

void take_things(const uint8_t *o, uint8_t first, uint8_t count);
void take_steps(const uint8_t *o);
void take_points(const uint8_t *o);
void rules_first(void);
#ifdef HOST
void rules_take(const uint8_t *o);
#endif

uint16_t rnd(void);
void zone_list(void);           /* live[] for the place of the player */
void zone_enter(void);          /* that, and the new picture */
void zones_new(void);
void controls_apply(void);
void anims_step(void);
void things_move(uint8_t first); /* 0: with the player. 2: from the shots on */
void pass_draw(void);           /* what the original does while it draws, then show_pass */
void message_low_show(uint8_t n);
void message_show(uint8_t n);
void message_clear(void);
void score_add(uint8_t tens);
void energy_lose(uint8_t n);
void cell_taken(void);
void thing_burst(thing_t *t);
void wait_passes(uint8_t n);
void station_reached(void);

#endif
