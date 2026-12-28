; A BIOS hard disk boot sector. LBA 1..64 contains the kernel.
bits 16
org 0x7c00
    cli
    xor ax,ax
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov sp,0x7c00
    sti
    mov si,packet
    mov ah,0x42
    int 0x13
    jc .error
    cli
    in al,0x92
    or al,2
    and al,0xfe
    out 0x92,al                  ; fast A20 gate
    lgdt [gdtr]
    mov eax,cr0
    or eax,1
    mov cr0,eax
    jmp 8:protected_mode
.error:
    mov ax,0x0e45
    int 0x10
    jmp $
align 4
packet:
    db 16,0
    dw 64,0,0x1000
    dq 1
align 8
gdt:
    dq 0, 0x00cf9a000000ffff, 0x00cf92000000ffff
gdtr:
    dw gdtr-gdt-1
    dd gdt
bits 32
protected_mode:
    mov ax,16
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
    mov ss,ax
    mov esp,0x90000
    cld
    mov eax,0x10000
    jmp eax
times 510-($-$$) db 0
dw 0xaa55
