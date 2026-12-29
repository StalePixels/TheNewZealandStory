; sp.py asset: data/scenery2.bin
; symbol: scenery2_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove scenery2_bin scene2
; scenery2_bin is the first byte of data/scenery2.bin. No length is stored after the data.

SECTION BANK_45

PUBLIC _scenery2_bin

_scenery2_bin:
    BINARY "../../data/scenery2.bin"
