.code32
.section .text.entry,"ax"
.global kernel_entry
.extern kernel_main
.extern __bss_start
.extern __bss_end
kernel_entry:
    cld
    xorl %eax,%eax
    movl $__bss_start,%edi
    movl $__bss_end,%ecx
    subl %edi,%ecx
    rep stosb
    pushl %edx
    call kernel_main
1:  cli
    hlt
    jmp 1b
.section .note.GNU-stack,"",@progbits
