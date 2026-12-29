; Loops for the interrupt and the view. fast.h describes them. Every routine keeps IX and IY.

SECTION code_user

PUBLIC _sprites_out, _sprites_off, _pattern_out, _tile_out

; for (; n; --n) for (k = 5; k; --k) z80_outp(0x57, *from++);
_sprites_out:
    pop de
    pop hl
    dec sp
    pop af                      ; A = n
    push de
    or a
    ret z
    ld c, 0x57
so_next:
    outi
    outi
    outi
    outi
    outi
    dec a
    jr nz, so_next
    ret

; for (; n; --n) for (k = 5; k; --k) z80_outp(0x57, k == 2 ? 0x40 : 0);
_sprites_off:
    ld b, l
    ld c, 0x57
    xor a
    ld l, 0x40                  ; not visible, and a fifth byte follows
sf_next:
    out (c), a
    out (c), a
    out (c), a
    out (c), l
    out (c), a
    djnz sf_next
    ret

; for (n = 128; n; --n) z80_outp(0x5B, *from++);
_pattern_out:
    ld bc, 0x805B
    otir
    ret

; for (c = 0; c < 8; ++c, to += 256) memcpy(to, from + 8 * c, 8);
_tile_out:
    pop bc
    pop de                      ; to
    pop hl                      ; from
    push bc
    ld a, 8
    ld bc, 64
to_next:
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    add de, 0xF8                ; the next column, 8 lines up
    dec a
    jr nz, to_next
    ret
