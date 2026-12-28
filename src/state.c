/* The state of the rules in main memory, and their tables, which
 * rules_load takes from the original. */
#include "rules/inside.h"

state_t g;
uint8_t zone_first[ZONES + 1];
thing_t things[THINGS];
uint8_t blob_dirs[16], slides[16], damage[5], points[4];
uint8_t frames0[11], frames1[11];
uint16_t zone_y, near_y, draw_y;
uint8_t shot_life[3];
