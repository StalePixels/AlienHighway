/* Main memory: the interrupt, the sound, the keys, the bytes of the original. */
#include <stdint.h>
#include <arch/zxn.h>
#include <compress/zx7.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "copper/copper.h"
#include "sprite/sprite.h"
#include "game.h"

volatile uint8_t ticks;
uint8_t hz60;
uint8_t sprite_bytes[SPRITES_MAX * 5];
volatile uint8_t sprite_n, sprites_ready;

/* The arguments of view/blit.asm. */
uint8_t *blit_to;
const uint8_t *blit_from;
uint8_t blit_n;

pic_t pic_now;

static uint8_t vectors[64];

/* ---- memory ---- */

uint8_t orig8(uint16_t a)
{
    ZXN_WRITE_MMU3(ORIG_PAGE(a));
    return *ORIG_PTR(a);
}

void page_unpack(uint8_t bank, uint8_t n, uint8_t page)
{
    uint8_t old6 = ZXN_READ_MMU6(), old7 = ZXN_READ_MMU7();
    const uint8_t *from = SP_PTR(0xC000);

    ZXN_WRITE_MMU6(SP_BANK16(bank));
    ZXN_WRITE_MMU7(SP_BANK16(bank) + 1);
    ZXN_WRITE_MMU2(page);
    from += *(const uint16_t *)(from + n * 2);
    dzx7_standard((void *)from, SP_PTR(WIN_TO));
    ZXN_WRITE_MMU6(old6);
    ZXN_WRITE_MMU7(old7);
}

/* ---- keys ---- */

uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

/* The keys of the controls that the menu chose, as the original reads them. */
uint8_t ask_keys(void)
{
    uint8_t k = 0, a, b;

    if (row_read(0xFD) & 0x10 && row_read(0xDF) & 0x08)
        return ASK_ABANDON;
    if (row_read(0xDF) & 0x01)
        return ASK_PAUSE;
    switch (g.controls) {
    case 0:                             /* Q, A, K, L, and the lowest row */
        if (row_read(0x7E))
            k = KEY_FIRE;
        if (row_read(0xFB) & 1)
            k |= KEY_FASTER;
        if (row_read(0xFD) & 1)
            k |= KEY_SLOWER;
        a = row_read(0xBF);
        if (a & 2)
            k |= KEY_RIGHT;
        if (a & 4)
            k |= KEY_LEFT;
        break;
    case 1:                             /* Interface 2: 6 to 0, or 1 to 5 */
        a = row_read(0xEF);
        b = row_read(0xF7);
        k = a;
        if (b & 0x10)
            k |= KEY_FIRE;
        if (b & 0x08)
            k |= KEY_FASTER;
        if (b & 0x04)
            k |= KEY_SLOWER;
        if (b & 0x02)
            k |= KEY_RIGHT;
        if (b & 0x01)
            k |= KEY_LEFT;
        break;
    case 2:                             /* Kempston */
        a = z80_inp(0x1F);
        if (a & 0x10)
            k = KEY_FIRE;
        if (a & 0x08)
            k |= KEY_FASTER;
        if (a & 0x04)
            k |= KEY_SLOWER;
        if (a & 0x01)
            k |= KEY_RIGHT;
        if (a & 0x02)
            k |= KEY_LEFT;
        break;
    default:                            /* 5, 6, 7, 8 and 0 */
        if (row_read(0xF7) & 0x10)
            k = KEY_LEFT;
        a = row_read(0xEF);
        if (a & 0x10)
            k |= KEY_SLOWER;
        if (a & 0x08)
            k |= KEY_FASTER;
        if (a & 0x04)
            k |= KEY_RIGHT;
        if (a & 0x01)
            k |= KEY_FIRE;
    }
    g.keys = k;
    return 0;
}

/* ---- sound ----
 *
 * The original switches its speaker on and off for exact times. Here those
 * times add up to levels, one for each video line, and the copper writes one to
 * the DAC at each line. wave is a ring: the sounds write at wave_in, the
 * interrupt reads at wave_out.
 */
#define LINE_T     224                  /* T-states of the original in a line */
#define LINES      312                  /* of the copper's list */
#define REST       0x40
#define WAVE       1024

uint8_t wave[WAVE];
volatile uint16_t wave_in, wave_out;
static uint8_t line_left = LINE_T, line_on;
static uint16_t frame_lines;
static uint8_t quiet;

static void line_put(void)
{
    uint16_t next = (wave_in + 1) & (WAVE - 1);

    while (next == wave_out)            /* the ring is full: the sound is a long one */
        intrinsic_halt();
    wave[wave_in] = REST + (line_on >> 1);
    wave_in = next;
    line_left = LINE_T;
    line_on = 0;
}

static void level(uint8_t on, uint16_t t)
{
    while (t >= line_left) {
        if (on)
            line_on += line_left;
        t -= line_left;
        line_put();
    }
    line_left -= (uint8_t)t;
    if (on)
        line_on += (uint8_t)t;
}

static void wave_end(void)
{
    if (line_left != LINE_T)
        line_put();
}

/* The original's delay is a loop of 24 T-states. */
static uint16_t loop_t(uint8_t n) { return n ? (uint16_t)n * 24 : 256 * 24; }

/* `count` times: the speaker changes 'cycles' times, for d each, then d falls. */
static void warble(uint8_t cycles, uint8_t d, uint8_t count, uint8_t fall)
{
    uint8_t c, on;
    uint16_t t;

    for (; count; --count) {
        t = loop_t(d) + 22;
        on = 0;
        for (c = cycles; c; --c)
            level(on ^= 1, t);
        level(0, 36);
        d -= fall;
    }
    wave_end();
}

static uint16_t dice = 0x1234;

static uint8_t dice_roll(void)
{
    dice = dice * 75 + 74;
    return dice >> 8;
}

/* Bursts of noise. Each lasts for a number of changes of the speaker, from
 * `more`, and a time, from `mask`: with `full` all of its bits are set. */
static void noise(uint8_t more, uint8_t mask, uint8_t full, uint8_t count)
{
    uint8_t n = 2, wait = 2, on, a;

    for (; count; --count) {
        on = 0;
        do
            level(on ^= 1, loop_t(wait) + 39);
        while (--n);
        n = (dice_roll() & more) + 1;
        a = dice_roll();
        wait = (full ? a | mask : a & mask) + 1;
        level(0, 200);
    }
    wave_end();
}

void sound_pass(uint8_t what)
{
    /* A pass waits for its sound in the original. So what is left of the last
     * one is less than a frame, and it goes. */
    if (!what)
        return;
    switch (what) {
    case SND_SHOT: warble(4, 0x46, 8, 0xFA); break;
    case SND_BUMP: warble(5, 0x1E, 6, 0x32); break;
    case SND_HIT: noise(0x0A, 0x3F, 0, 8); break;
    case SND_CANISTER: noise(0x02, 0xCC, 0, 12); break;
    default: noise(0x05, 0x07, 1, 9);
    }
}

void sound_warble(void) { warble(4, 0x1E, 0x28, 2); }

void sound_noise(uint8_t d)
{
    uint8_t n;

    for (n = 2; n; --n) {
        level(1, 24 * 2);
        level(0, 24 * 2);
        level(1, loop_t(d));
        level(0, loop_t(d));
    }
    wave_end();
}

/* Two tones together. The speaker changes when one of two counters ends: one
 * is a step longer than the other. High byte: how long. Low byte: the pitch. */
void sound_tones(uint16_t hl)
{
    uint8_t l = (uint8_t)hl, d = l, e = l - 1, on = 0, step;
    uint16_t left = (hl & 0xFF00) ? (hl & 0xFF00) : 0;

    while (left) {
        /* To the next change: d and e count up to 256. */
        step = d > e ? (uint8_t)(0 - d) : (uint8_t)(0 - e);
        if (!step)
            step = 255;
        if (step > left)
            step = (uint8_t)left;
        level(on, (uint16_t)step * 56);
        left -= step;
        d += step;
        e += step;
        if (!d) {
            d = l;
            on ^= 1;
        }
        if (!e) {
            e = l - 1;
            on ^= 1;
        }
    }
    level(0, 100);
    wave_end();
}

/* Writes n samples from `from` to the copper's list, from the low byte of the
 * address in its memory. A sample is the low byte of a MOVE, 4 bytes from the
 * next one. When send_still is not 0, all of them are the first. */
static const uint8_t *send_from;
static uint8_t send_n, send_at, send_still;
static const uint8_t rest = REST;

static void samples_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_still)
    or a,a
    ld a,0x23                   ; inc hl
    jr z,samples_step
    xor a,a                     ; nop
samples_step:
    ld (samples_inc),a
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_at)
    ld c,a
samples_loop:
    ld a,c
    nextreg 0x61,a
    add a,4
    ld c,a
    ld a,(hl)
samples_inc:
    inc hl
    nextreg 0x60,a
    djnz samples_loop
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    const uint8_t *p = send_from;
    uint8_t n = send_n, at = send_at;

    do {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *p);
        at += 4;
        if (!send_still)
            ++p;
    } while (--n);
}
 */

/* A frame of samples, from the line that the beam comes to next. */
static void wave_frame(void)
{
    uint16_t have = (wave_in - wave_out) & (WAVE - 1), todo = frame_lines, line, n;

    if (!have) {
        if (quiet)
            return;
        quiet = 1;
    } else
        quiet = 0;
    line = ((uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) + 3;
    if (line >= frame_lines)
        line -= frame_lines;
    while (todo) {
        n = 64 - (line & 63);           /* to the end of 256 bytes */
        if (n > frame_lines - line)
            n = frame_lines - line;
        if (n > todo)
            n = todo;
        if (have) {
            if (n > have)
                n = have;
            if (n > WAVE - wave_out)
                n = WAVE - wave_out;
            send_still = 0;
            send_from = wave + wave_out;
            wave_out = (wave_out + n) & (WAVE - 1);
            have -= n;
        } else {
            send_still = 1;
            send_from = &rest;
        }
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(line >> 6));
        send_at = (uint8_t)(line << 2) + 3;
        send_n = (uint8_t)n;
        samples_send();
        todo -= n;
        line += n;
        if (line == frame_lines)
            line = 0;
    }
}

/* ---- the frame interrupt ---- */

static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld a,(_sprite_n)
    or a,a
    ret z
    ld hl,_sprite_bytes
    ld c,0x57
sprites_send_loop:
    outi
    outi
    outi
    outi
    outi
    dec a
    jr nz,sprites_send_loop
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint16_t n = sprite_n * 5;
    const uint8_t *p = sprite_bytes;

    IO_SPRITE_SLOT = 0;
    for (; n; --n)
        IO_SPRITE_ATTRIBUTE = *p++;
}
 */

static void frame(void)
{
    if (sprites_ready) {
        sprites_send();
        sprites_ready = 0;
    }
    wave_frame();
    ++ticks;
}

void tick_wait(void)
{
    uint8_t t = ticks;

    while (t == ticks)
        intrinsic_halt();
}

void time_wait(uint16_t ms)
{
    uint8_t frame_ms = hz60 ? 17 : 20;

    for (; ms >= frame_ms; ms -= frame_ms)
        tick_wait();
}

void sprites_hide(void)
{
    uint16_t n;

    while (sprites_ready)
        ;
    for (n = 0; n != SPRITES_MAX * 5; ++n)
        sprite_bytes[n] = n % 5 == 3 ? 0x40 : 0;
    sprite_n = SPRITES_MAX;
    sprites_ready = 1;
    tick_wait();
}

/* A line of the copper's list: wait, then write the DAC. */
static uint16_t line_code[2];

void sys_start(void)
{
    uint16_t n;
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    frame_lines = hz60 ? 262 : LINES;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs on */
    sp_copper_mode(SP_COPPER_STOP);
    line_code[1] = SP_COPPER_MOVE(0x2D, REST);
    for (n = 0; n != LINES; ++n) {
        line_code[0] = SP_COPPER_WAIT(n, 0);
        sp_copper_load(n * 2, line_code, 2);
    }
    line_code[0] = SP_COPPER_HALT;
    sp_copper_load(LINES * 2, line_code, 1);
    sp_copper_mode(SP_COPPER_FRAME);
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_clip_set(0, 255, 0, 143);
    /* The sprite with the lowest number is on top. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    sp_irq_im2_on(table, frame);
}
