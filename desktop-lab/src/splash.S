/* Native 16-bit Nova OS animation. No controller code from another OS. */
.code16
.section .text
.global _start
_start:
    movw $0x0013,%ax
    int $0x10
    movb $0x0f,%ah
    int $0x10
    cmpb $0x13,%al
    jne unusable
    movw $0x2000,%ax
    movw %ax,%ds
    movw $0xa000,%ax
    movw %ax,%es
    cld
    movw $0x03c8,%dx
    xorw %ax,%ax
    outb %al,%dx
    incw %dx
    xorw %si,%si
    movw $768,%cx
    rep outsb
    xorw %di,%di
    movw $32000,%cx
    movw $(NIGHT*257),%ax
    rep stosw
    movw $2712,%ax
    call tone
    xorw %bx,%bx
orbit:
    cmpw $2,%bx
    jb 1f
    movw %cs:trail-4(%bx),%di
    movw $(NIGHT*257),%ax
    call dot
1:  movw %cs:trail(%bx),%di
    movw $(GLINT*257),%ax
    call dot
    movw $1,%bp
    call wait_ticks
    addw $2,%bx
    cmpw $26,%bx
    jb orbit
    movw $1810,%ax
    call tone
    xorw %di,%di
    movw $768,%si
    movw $(100*160),%cx
    rep movsw
    movw $3,%bp
    call wait_ticks
    inb $0x61,%al
    andb $0xfc,%al
    outb %al,$0x61
    movw $64,%bx
title:
    movw $(100*320),%di
    movw $(768+100*320),%si
    movw $56,%dx
row:
    movw %bx,%cx
    rep movsb
    movw $320,%ax
    subw %bx,%ax
    addw %ax,%di
    addw %ax,%si
    decw %dx
    jnz row
    movw $2,%bp
    call wait_ticks
    addw $64,%bx
    cmpw $320,%bx
    jbe title
    /* Ensure full brand artwork before cycling the loading indicator. */
    xorw %di,%di
    movw $768,%si
    movw $32000,%cx
    rep movsw
    xorw %bx,%bx
    movw $16,%dx
spin:
    pushw %dx
    xorw %si,%si
spindot:
    movw %cs:ring(%si),%di
    movw $(DIM*257),%ax
    cmpw %bx,%si
    jne 2f
    movw $(GLINT*257),%ax
2:  call dot
    addw $2,%si
    cmpw $16,%si
    jb spindot
    movw $2,%bp
    call wait_ticks
    addw $2,%bx
    andw $14,%bx
    popw %dx
    decw %dx
    jnz spin
    clc
    lret
unusable:
    stc
    lret
dot:
    movw %ax,%es:(%di)
    movw %ax,%es:320(%di)
    ret
tone:
    pushw %ax
    movb $0xb6,%al
    outb %al,$0x43
    popw %ax
    outb %al,$0x42
    movb %ah,%al
    outb %al,$0x42
    inb $0x61,%al
    orb $3,%al
    outb %al,$0x61
    ret
wait_ticks:
    pushw %bx
    xorw %ax,%ax
    int $0x1a
    movw %dx,%bx
    sti
3:  hlt
    xorw %ax,%ax
    int $0x1a
    subw %bx,%dx
    cmpw %bp,%dx
    jb 3b
    popw %bx
    ret

.p2align 1
trail:
 .word 72*320+122,66*320+121,60*320+122,55*320+125,50*320+130
 .word 46*320+134,42*320+139,39*320+144,36*320+151,34*320+158
 .word 33*320+165,32*320+172,33*320+179
ring:
 .word 167*320+159,169*320+164,173*320+166,177*320+164
 .word 179*320+159,177*320+154,173*320+152,169*320+154
.section .note.GNU-stack,"",@progbits
