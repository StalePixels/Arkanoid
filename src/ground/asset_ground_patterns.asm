; sp.py asset: data/ground.bin
; symbol: ground_patterns
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove ground_patterns ground
; ground_patterns is the first byte of data/ground.bin. No length is stored after the data.

SECTION BANK_21_H

PUBLIC _ground_patterns

_ground_patterns:
    BINARY "../../data/ground.bin"
