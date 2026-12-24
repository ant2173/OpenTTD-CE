ENTRY(ce_entry)
SECTIONS {
 . = 0x11000; .text : { *(.text*) *(.ilram*) *(.rodata*) }
 . = ALIGN(0x1000); .data : { *(.data*) }
 . = ALIGN(0x1000); .bss (NOLOAD) : { *(.bss*) *(COMMON) }
 . = ALIGN(0x1000); .idata : { KEEP(*(.idata)) }
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) *(.eh_frame*) *(.note*) }
}
