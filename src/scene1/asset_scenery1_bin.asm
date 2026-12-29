; sp.py asset: data/scenery1.bin
; symbol: scenery1_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove scenery1_bin scene1
; scenery1_bin is the first byte of data/scenery1.bin. No length is stored after the data.

SECTION BANK_44

PUBLIC _scenery1_bin

_scenery1_bin:
    BINARY "../../data/scenery1.bin"
