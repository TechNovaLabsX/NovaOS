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
    cli
    xorw %ax,%ax
    movw %ax,%ds
    lgdt gdt_pointer
    movl %cr0,%eax
    orl $1,%eax
    movl %eax,%cr0
    ljmp $0x08,$protected_mode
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
drive: .byte 0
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
    movl $0x10000,%eax
    jmp *%eax
.org 510
.word 0xaa55
.section .note.GNU-stack,"",@progbits
