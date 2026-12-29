; sp.py asset: data/scenery3.bin
; symbol: scenery3_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove scenery3_bin scene3
; scenery3_bin is the first byte of data/scenery3.bin. No length is stored after the data.

SECTION BANK_46

PUBLIC _scenery3_bin

_scenery3_bin:
    BINARY "../../data/scenery3.bin"
