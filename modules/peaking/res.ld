SECTIONS {
  . = RESBASE;
  .text : { *(.text.start) *(.text*) *(.rodata*) }
  .data : { *(.data*) }
  _img_end = .;
  .bss  : { *(.bss*) *(COMMON) }
  _res_end = .;
  /DISCARD/ : { *(.comment) *(.eh_frame*) }
}
