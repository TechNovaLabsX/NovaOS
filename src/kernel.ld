OUTPUT_FORMAT(elf32-i386)
ENTRY(kernel_entry)
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS{
 . = 0x10000;
 .text : { *(.text.entry) *(.text*) } :code
 .rodata : { *(.rodata*) } :code
 .data : { *(.data*) } :data
 .bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON); __bss_end = .; } :data
 /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment*) }
}
