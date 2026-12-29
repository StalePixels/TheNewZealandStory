; sp.py asset: data/scenery4.bin
; symbol: scenery4_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove scenery4_bin scene4
; scenery4_bin is the first byte of data/scenery4.bin. No length is stored after the data.

SECTION BANK_47

PUBLIC _scenery4_bin

_scenery4_bin:
    BINARY "../../data/scenery4.bin"
