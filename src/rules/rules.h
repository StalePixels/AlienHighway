/* The rules of the game: docs/map.md has them in words. They change the state
 * and call show_pass; they never draw. All of the state is in main memory, so
 * that the view and the tests can read it. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define LANES 0x49              /* the width of the road */
#define ZONE_LENGTH 176
#define ZONES 32
#define THINGS 240              /* in all zones */
#define NEAR_MAX 44             /* in reach at one time */
#define FIRST_THING 5           /* in live[]: after the player, the Terratron and the shots */

#define GONE 0xFE               /* thing_t.x */
#define END 0xFF

enum { T_PLAYER = 0, T_SHOT = 1, T_HOPPER = 2, T_SPINNER = 3, T_BLOB = 4, T_DISC = 5, T_ARROW = 6,
    T_GLASS = 7, T_RISER = 8, T_TERRATRON = 9, T_FLOATER = 0x12, T_HUNTER = 0x13, T_CELL = 0x15,
    T_PIT = 0x16, T_SPRING = 0x17, T_CANISTER = 0x18, T_GATE = 0x19, T_BARREL = 0x1A };

#define SPD_ROLL 0x40           /* a barrel that was just pushed */
#define SPD_BURST 0x80          /* the thing explodes */
#define DIR_HIDE 0x80           /* a riser that has something on it stays down */

typedef struct {
    uint8_t x;                  /* across the road, 0 to 0x48, GONE or END */
    uint16_t y;                 /* along the road */
    uint8_t frame;              /* the first picture, an index of pictures */
    uint8_t type;
    uint8_t dir;                /* 0 to 7 */
    uint8_t spd;
    uint8_t anim;               /* which counter of anims[] moves its picture */
    uint8_t dir0;
    uint8_t home;               /* its number in things[] */
} thing_t;

/* What anims[] has, by the number that thing_t.anim gives. */
enum { AN_NONE = 0x0D, AN_PLAYER = 0x0E, AN_SWING4 = 0x0F, AN_SWING3 = 0x10, AN_TURN4 = 0x11, AN_TURN3 = 0x12, AN_FLIP = 0x13 };

typedef struct {
    thing_t live[FIRST_THING + NEAR_MAX + 1];
    uint8_t anims[20];
    uint16_t seed;
    uint8_t zone;               /* 1 to 32 or more */
    uint8_t order[ZONES];       /* which zone of the tape is at each place */
    uint8_t controls;           /* 0 to 3, as in the menu */
    uint8_t keys;               /* KEY_*, for this pass */
    uint8_t energy;             /* 0 to 21 */
    uint8_t cells;              /* parts of the Terratron, 0 to 7 */
    uint8_t time;               /* bars that are left */
    uint16_t bar;               /* passes until the next bar goes */
    uint8_t score[5];           /* digits plus 1, 0 for one that is dark; tens first is score[4] */
    uint8_t high[5];
    uint8_t message;            /* MSG_* that shows, or MSG_NONE */
    uint8_t message_zone;       /* the number in MSG_ZONE */
    uint8_t sounds;             /* SND_* of this pass */
    uint8_t again;              /* 1 after the first time to the end: the aliens are faster */
    uint8_t drawn;              /* things in the picture */
    uint16_t ticks;             /* how long the original takes for this pass, in 256 T-states */
} state_t;

extern state_t g;

#define KEY_FIRE 1
#define KEY_FASTER 2
#define KEY_SLOWER 4
#define KEY_RIGHT 8
#define KEY_LEFT 16

#define SND_SHOT 0x02
#define SND_HIT 0x08
#define SND_BUMP 0x10
#define SND_PLAYER 0x40
#define SND_CANISTER 0x80
#define SND_HURT 0x01           /* as SND_PLAYER, for some passes after energy is lost */

enum { MSG_OVER, MSG_ABANDONED, MSG_TIME_OUT, MSG_PAUSE, MSG_TRANSPORT, MSG_ENERGISE, MSG_TIME_LOW,
    MSG_ENERGY_LOW, MSG_ZONE2, MSG_ZONE1, MSG_COMPUTER, MSG_TRANSFORM, MSG_NONE = 0xFF };

/* Asked of the program around the rules. */
#define ASK_ABANDON 1
#define ASK_PAUSE 2
#define EV_ZONE 1               /* the picture of the road changes: g.zone */
#define EV_ENTER 2              /* the first picture of a game */
#define EV_PAUSE 3              /* returns when the pause ends */
#define EV_BEEP 4               /* arg: the two tones, as the original's HL */
#define EV_WARBLE 5             /* arg: 0 at the terminal's door, 1 the same again */
#define EV_STATION 6            /* the industrial complex is hit: the flash, and what is left of it */
#define EV_WAIT 7               /* arg: thousandths of a second */
#define EV_END_PAGE 8           /* the texts of the end; returns after ENTER */

#ifndef HOST
void show_pass(void);
void show_event(uint8_t what, uint16_t arg);
uint8_t ask_keys(void);         /* reads the controls into g.keys. Returns ASK_* */
#endif

/* Bank rules. */
void *rules_load(void);         /* once: takes the tables of the original */
void *rules_menu_start(void);   /* the zone behind the menu */
void *rules_menu_pass(void);
void *rules_game(void);  /* from the menu: games, until one does not get to the end */
void *rules_menu_score(void);    /* the high score, and no score */

#endif
