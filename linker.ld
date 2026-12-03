ENTRY(Reset_Handler)

MEMORY {
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

_Min_Heap_Size  = 0x400;   /* 1 KB minimum heap reservation */
_Min_Stack_Size = 0x1000;  /* 4 KB minimum stack reservation */

/* Top of RAM: Cortex-M3 loads initial MSP from vector_table[0] */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS {
    /* Vector table must sit at the start of FLASH (0x00000000) */
    .isr_vector : {
        . = ALIGN(4);
        _sisr_vector = .;
        KEEP(*(.isr_vector))
        . = ALIGN(4);
        _eisr_vector = .;
    } > FLASH

    /* Executable code */
    .text : {
        . = ALIGN(4);
        _stext = .;
        *(.text)
        *(.text*)
        *(.glue_7)         /* ARM/Thumb interworking glue */
        *(.glue_7t)
        *(.eh_frame)

        KEEP(*(.init))
        KEEP(*(.fini))

        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* Read-only constants, string literals, lookup tables */
    .rodata : {
        . = ALIGN(4);
        _srodata = .;
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
        _erodata = .;
    } > FLASH

    /* ARM exception unwinding tables (if emitted by toolchain) */
    .ARM.extab : {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > FLASH

    .ARM.exidx : {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > FLASH

    /* C/C++ pre-init, constructor, and destructor pointer arrays */
    .preinit_array : {
        . = ALIGN(4);
        __preinit_array_start = .;
        KEEP(*(.preinit_array*))
        __preinit_array_end = .;
    } > FLASH

    .init_array : {
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        __init_array_end = .;
    } > FLASH

    .fini_array : {
        . = ALIGN(4);
        __fini_array_start = .;
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array*))
        __fini_array_end = .;
    } > FLASH

    /* Initialized globals/statics: VMA in RAM, LMA in FLASH */
    _sidata = LOADADDR(.data);
    .data : {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    /* Zero-initialized globals/statics in RAM (not stored in FLASH) */
    .bss (NOLOAD) : {
        . = ALIGN(4);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        __bss_end__ = _ebss;
    } > RAM

    /* Verify RAM has enough room for minimum heap and stack */
    ._user_heap_stack (NOLOAD) : {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Heap_Size;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } > RAM

    /* Strip unnecessary toolchain attributes from final ELF */
    /DISCARD/ : {
        *(.ARM.attributes)
        *(.comment)
    }
}
