ENTRY(_user_start)
SECTIONS {
    . = 0x40000000;   /* USER_BASE，低半任意选一块 */
    .text   : { *(.text*) }
    .rodata : { 
        *(.rodata*)
    }
    .data ALIGN(0x1000) : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
}