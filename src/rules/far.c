/* The rules take their tables of the original from its pages. */
#include <arch/zxn.h>

#include "inside.h"
#include "game.h"

void *rules_load(void)
{
    ZXN_WRITE_MMU3(ORIG_PAGE(0x7100));
    take_things(ORIG_PTR(0x7100), 0, 160);          /* to 0x7AFF, the end of the page */
    ZXN_WRITE_MMU3(ORIG_PAGE(0x7B00));
    take_things(ORIG_PTR(0x7B00), 160, THINGS - 160);
    take_steps(ORIG_PTR(0x8400));
    ZXN_WRITE_MMU3(ORIG_PAGE(0x9A34));
    take_points(ORIG_PTR(0x9A34));
    rules_first();
    return 0;
}
