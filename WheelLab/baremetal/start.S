# QEMU's Multiboot loader supplies a flat 32-bit code segment.
.section .multiboot,"a"
.balign 4
.long 0x1badb002, 0, -0x1badb002
.section .bss
.balign 16
.space 16384
stack_top:
.text
.global _start, timer_irq
_start:
    cli
    cld
    mov $stack_top, %esp
    call run
1:  hlt
    jmp 1b
timer_irq:
    pushal
    incl clock_ticks
    movb $0x20, %al
    outb %al, $0x20
    popal
    iret
.section .note.GNU-stack,"",@progbits
