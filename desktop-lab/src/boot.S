/* NovaOS legacy BIOS stage. Read a bounded contiguous kernel via BIOS EDD. */
.code16
.section .text
.global _start
_start:
    ljmp $0x0000, $real
real:
    cli
    xorw %ax,%ax
    movw %ax,%ss
    movw $0x7c00,%sp
    movw %ax,%ds
    movw %ax,%es
    cld
    sti
    movb %dl,drive
    movw $0x55aa,%bx
    movb $0x41,%ah
    int $0x13
    jc failed
    cmpw $0xaa55,%bx
    jne failed
    testw $1,%cx
    jz failed
    movb drive,%dl
    movw $packet,%si
    movb $0x42,%ah
    int $0x13
    jc failed
    call splash
    cli
    xorw %ax,%ax
    movw %ax,%ds
    lgdt gdt_pointer
    movl %cr0,%eax
    orl $1,%eax
    movl %eax,%cr0
    ljmp $0x08,$protected_mode
/* Image is optional: if the read fails, still boot the text console. */
splash:
    xorw %ax,%ax
    movw %ax,%ds
    movb drive,%dl
    movw $splash_packet,%si
    movb $0x42,%ah
    int $0x13
    jc splash_done
    movw $anim_packet,%si
    movb drive,%dl
    movb $0x42,%ah
    int $0x13
    jc splash_done
    lcall $0x3000,$0
    jc splash_restore_text
    xorw %ax,%ax
    movw %ax,%ds
    movb $1,gui_mode
#ifndef NOVA_LEGACY_ONLY
    movw %ax,%es
    movw $0x6000,%di
    movw $0x0143,%cx
    movw $0x4f01,%ax
    int $0x10
    cmpw $0x004f,%ax
    jne splash_done
    movb (%di),%al
    andb $0x81,%al
    cmpb $0x81,%al
    jne splash_done
    cmpb $32,25(%di)
    jne splash_done
    cmpw $800,18(%di)
    jne splash_done
    cmpw $600,20(%di)
    jne splash_done
    movw 16(%di),%ax
    cmpw $3200,%ax
    jb splash_done
    cmpw $16384,%ax
    ja splash_done
    testb $3,%al
    jnz splash_done
    movl 40(%di),%eax
    cmpl $0x100000,%eax
    jb splash_done
    cmpl $0xff600000,%eax
    ja splash_done
    testb $3,%al
    jnz splash_done
    cmpb $8,31(%di)
    jne splash_done
    cmpb $8,33(%di)
    jne splash_done
    cmpb $8,35(%di)
    jne splash_done
    cmpb $8,34(%di)
    jne splash_done
    movb 32(%di),%al
    movb 36(%di),%ah
    cmpw $0x0010,%ax
    je 4f
    cmpw $0x1000,%ax
    jne splash_done
4:  movw $0x4143,%bx
    movw $0x4f02,%ax
    int $0x10
    cmpw $0x004f,%ax
    jne splash_done
    movb $2,gui_mode
#endif
    ret
splash_restore_text:
    movw $0x0003,%ax
    int $0x10
splash_done:
    ret
failed:
    xorw %ax,%ax
    movw %ax,%ds
    movw $error,%si
1:  lodsb
    testb %al,%al
    jz stop
    movw $0x0007,%bx
    movb $0x0e,%ah
    int $0x10
    jmp 1b
stop:
    cli
    hlt
    jmp stop
.align 4
packet:
    .byte 0x10,0
    .word KERNEL_SECTORS
    .word 0,0x1000
    .quad 1
splash_packet:
    .byte 0x10,0
    .word 127
    .word 0,0x2000
    .quad (1+KERNEL_SECTORS)
anim_packet:
    .byte 0x10,0
    .word 8
    .word 0,0x3000
    .quad (128+KERNEL_SECTORS)
drive: .byte 0
gui_mode: .byte 0
error: .asciz "Nova OS: disk read error"
.align 8
gdt:
    .quad 0
    .quad 0x00cf9a000000ffff
    .quad 0x00cf92000000ffff
gdt_end:
gdt_pointer:
    .word gdt_end-gdt-1
    .long gdt
.code32
protected_mode:
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movw %ax,%fs
    movw %ax,%gs
    movl $0x90000,%esp
    movzbl gui_mode,%edx
    movl $0x10000,%eax
    jmp *%eax
.org 510
.word 0xaa55
.section .note.GNU-stack,"",@progbits
