bits 32
section .start
extern bss_start, bss_end, kernel, interrupt
global start
start:
    mov edi,bss_start
    mov ecx,bss_end
    sub ecx,edi
    xor eax,eax
    rep stosb
    call kernel
    cli
    hlt
; Normalize exceptions that already have a CPU-supplied error code.
section .text
%assign n 0
%rep 34
isr%+n:
%if n != 8 && n != 10 && n != 11 && n != 12 && n != 13 && n != 14 && n != 17 && n != 21 && n != 29 && n != 30
    push dword 0
%endif
    push dword n
    jmp isr_dispatch
%assign n n+1
%endrep
isr_dispatch:
    pushad
    cld
    push esp
    call interrupt
    mov esp,eax                 ; may restore another task's stack
    popad
    add esp,8
    iretd
section .rodata
global vectors
vectors:
%assign n 0
%rep 34
    dd isr%+n
%assign n n+1
%endrep
section .note.GNU-stack noalloc noexec nowrite progbits
