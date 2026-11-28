ENTRY(kernel_main)

SECTIONS
{
    /* Ядро починається рівно з адреси 0x1000 - саме туди його кладе boot.asm */
    . = 0x1000;

    .text : {
        *(.entry)               /* kernel_main - ПЕРШОЮ */
        *(.text .text.*)
    }

    .rodata : {
        *(.rodata .rodata.*)    /* константи та рядки (включно з .rodata.str1.1) */
    }

    .data : {
        *(.data .data.*)
    }

    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    }
}
