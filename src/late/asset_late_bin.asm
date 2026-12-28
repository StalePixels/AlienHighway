; sp.py asset: data/late.bin
; symbol: late_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove late_bin late
; late_bin is the first byte of data/late.bin. No length is stored after the data.

SECTION BANK_23

PUBLIC _late_bin

_late_bin:
    BINARY "../../data/late.bin"
