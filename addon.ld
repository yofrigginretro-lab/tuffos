ENTRY(_start)
SECTIONS
{
  . = 0x200000;
  .text : { *(.start) *(.text) }
  .rodata : { *(.rodata*) }
  .data : { *(.data) }
  .bss : { *(COMMON) *(.bss) }
}
