bits 16
org 0x7C00

KERNEL_LOAD_ADDR equ 0x1000     ; куди кладемо ядро в пам'яті
KERNEL_LBA       equ 1          ; LBA 0 = boot-сектор, LBA 1 = перший сектор ядра

PML4 equ 0x10000                ; таблиці сторінок (по 4 КБ кожна)
PDPT equ 0x11000
PD   equ 0x12000

%ifndef KERNEL_SECTORS
%define KERNEL_SECTORS 32
%endif

; =====================================================================
; КРОК 1. Реальний режим (16 біт): читаємо ядро з диска, перевіряємо CPU
; =====================================================================
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    mov [boot_drive], dl

    mov si, msg_loading
    call print_string

    ; Чи підтримує BIOS читання по LBA (int 0x13, ah=0x42)?
    mov ah, 0x41
    mov bx, 0x55AA
    mov dl, [boot_drive]
    int 0x13
    jc disk_error
    cmp bx, 0xAA55
    jne disk_error
    test cx, 1
    jz disk_error

    ; Читаємо ядро (параметри лежать у disk_packet нижче)
    mov si, disk_packet
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc disk_error

    ; Чи є інструкція CPUID? (якщо можна перемкнути біт 21 в EFLAGS - є)
    pushfd
    pop eax
    mov ecx, eax
    xor eax, 1 << 21
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    xor eax, ecx
    jz no_long_mode

    ; Чи є розширені функції CPUID (0x80000001)?
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb no_long_mode

    ; Біт 29 в EDX = процесор вміє long mode (64 біт)
    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz no_long_mode

    ; Вмикаємо лінію A20 (щоб бачити пам'ять вище 1 МБ)
    in al, 0x92
    or al, 2
    and al, 0xFE            ; біт 0 = reset, його чіпати не можна
    out 0x92, al

    ; Переходимо в 32-бітний protected mode
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1               ; PE
    mov cr0, eax
    jmp 0x08:protected_mode


; --------------------------------
; Помилки та вивід через BIOS (16 біт)
; --------------------------------

disk_error:
    mov si, msg_disk
    jmp fail

no_long_mode:
    mov si, msg_no64

fail:
    call print_string
.hang:
    cli
    hlt
    jmp .hang

print_string:
    lodsb
    cmp al, 0
    je .done
    mov ah, 0x0E
    mov bh, 0
    int 0x10
    jmp print_string
.done:
    ret


; =====================================================================
; GDT: порожній, 32-біт код, 32-біт дані, 64-біт код
; =====================================================================

gdt_start:
    dq 0                        ; 0x00 - порожній

    dw 0xFFFF, 0                ; 0x08 - код 32 біт (flat, 4 ГБ)
    db 0, 10011010b, 11001111b, 0

    dw 0xFFFF, 0                ; 0x10 - дані (flat, 4 ГБ)
    db 0, 10010010b, 11001111b, 0

    dw 0xFFFF, 0                ; 0x18 - код 64 біт (біт L = 1, біт D = 0)
    db 0, 10011010b, 00101111b, 0
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start


; =====================================================================
; КРОК 2. Protected mode (32 біт): будуємо таблиці сторінок і вмикаємо long mode
; Тут EDI/ECX - повні 32 біти, тож пам'ять за 0x10000 нарешті досяжна.
; =====================================================================

bits 32
protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    ; Очищаємо 3 сторінки (PML4, PDPT, PD) = 3 * 4096 / 4 dword
    mov edi, PML4
    xor eax, eax
    mov ecx, 3 * 4096 / 4
    rep stosd

    mov dword [PML4], PDPT | 3  ; PML4[0] -> PDPT (present + writable)
    mov dword [PDPT], PD | 3    ; PDPT[0] -> PD

    ; PD: 512 записів по 2 МБ = перший 1 ГБ відображений "адреса = адреса"
    mov edi, PD
    mov eax, 0x83               ; present + writable + 2 МБ-сторінка
    mov ecx, 512
.fill:
    mov [edi], eax
    add eax, 0x200000
    add edi, 8
    loop .fill

    mov eax, PML4
    mov cr3, eax                ; CR3 = адреса кореневої таблиці

    mov eax, cr4
    or eax, 1 << 5              ; PAE
    mov cr4, eax

    mov ecx, 0xC0000080         ; MSR EFER
    rdmsr
    or eax, 1 << 8              ; LME (Long Mode Enable)
    wrmsr

    mov eax, cr0
    or eax, 1 << 31             ; PG - увімкнули сторінкову адресацію => long mode активний
    mov cr0, eax

    jmp 0x18:long_mode_start    ; стрибок у 64-бітний сегмент коду


; =====================================================================
; КРОК 3. Long mode (64 біт): передаємо керування ядру
; =====================================================================

bits 64
long_mode_start:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov rsp, 0x90000
    mov rax, KERNEL_LOAD_ADDR
    call rax                    ; call (а не jmp), щоб стек був вирівняний як для звичайної функції

.hang:
    cli
    hlt
    jmp .hang


; --------------------------------
; Дані (16 біт)
; --------------------------------

bits 16

boot_drive db 0

align 4
disk_packet:                    ; Disk Address Packet для int 0x13, ah=0x42
    db 0x10, 0                  ; розмір пакета, зарезервовано
    dw KERNEL_SECTORS           ; скільки секторів читати
    dw KERNEL_LOAD_ADDR, 0      ; куди: зміщення, сегмент
    dq KERNEL_LBA               ; з якого сектора диска

msg_loading db "Loading OaS 64-bit kernel...", 13, 10, 0
msg_disk    db "Disk read error!", 13, 10, 0
msg_no64    db "This CPU has no 64-bit mode!", 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xAA55
