; sp.py asset: data/base.bin
; symbol: base_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove base_bin base
; base_bin is the first byte of data/base.bin. No length is stored after the data.

SECTION BANK_22

PUBLIC _base_bin

_base_bin:
    BINARY "../../data/base.bin"
