; Copies for Layer 2. The arguments are the variables blit_to, blit_from and
; blit_n, in main memory.
SECTION BANK_17

PUBLIC _tile_put
EXTERN _blit_to, _blit_from, _blit_n

; void tile_put(void): blit_n rows of 8 pixels, from blit_from to blit_to on the
; screen, which is 256 wide. Index 227 is left out. Keeps IX and IY.
;
; In C:
;   uint8_t *t = blit_to; const uint8_t *f = blit_from; uint8_t n = blit_n, k;
;   for (; n; --n, t += 248)
;       for (k = 8; k; --k, ++f, ++t)
;           if (*f != 227) *t = *f;
_tile_put:
    ld hl,(_blit_from)
    ld de,(_blit_to)
    ld a,(_blit_n)
    ld b,a
tile_row:
    ld a,227
    ld c,255                    ; ldix counts BC down, and B must stay
    ldix
    ldix
    ldix
    ldix
    ldix
    ldix
    ldix
    ldix
    ld a,248
    add a,e
    ld e,a
    jr nc,tile_next
    inc d
tile_next:
    djnz tile_row
    ret
