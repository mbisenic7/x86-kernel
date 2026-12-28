ENTRY(start)
SECTIONS {
    . = 0x10000;
    .text : { KEEP(*(.start)) *(.text*) }
    .rodata : { *(.rodata*) }
    . = ALIGN(4096);
    .data : { *(.data*) }
    .bss : { bss_start = .; *(.bss*) *(COMMON) bss_end = .; }
    ASSERT(bss_end < 0x80000, "kernel would overlap bootstrap stack")
    /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.note*) }
}
