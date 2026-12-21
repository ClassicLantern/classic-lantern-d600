/* relocatable module: .bss goes inside the file (zeros) so the loader allocates exactly the file size */
SECTIONS { . = MODBASE; .text : { *(.text.start) *(.text*) *(.rodata*) } .data : { *(.data*) *(.bss*) *(COMMON) . = ALIGN(4); } _mod_end = .; /DISCARD/ : { *(.comment) *(.eh_frame*) } }
