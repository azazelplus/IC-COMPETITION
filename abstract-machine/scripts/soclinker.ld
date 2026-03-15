ENTRY(_start)

MEMORY {
  ROM (rx)  : ORIGIN = 0x30000000, LENGTH = 16M
  RAM (rwx) : ORIGIN = 0xa0000000, LENGTH = 512M
}

_rom_end  = ORIGIN(ROM)  + LENGTH(ROM);
_ram_end   = ORIGIN(RAM)   + LENGTH(RAM);

/* 必须确保每个写入rom的段大小都是8的整数倍，以便 bootloader 以8字节为单位快速加载 */
SECTIONS {
  /* ROM */
  . = ORIGIN(ROM);

  . = ALIGN(8);
  .entry : {
    KEEP(*(.entry))
    KEEP(*(.entry.fsbl))
    . = ALIGN(8);
  } > ROM

  /* RAM */
  . = ORIGIN(RAM);

  . = ALIGN(8);
  .entry.ssbl : {
    KEEP(*(.entry.ssbl))
    . = ALIGN(8);
  } > RAM AT> ROM
  _ssbl_start = ADDR(.entry.ssbl);
  _ssbl_end   = ADDR(.entry.ssbl) + SIZEOF(.entry.ssbl);
  _ssbl_load = LOADADDR(.entry.ssbl);

  . = ALIGN(8);
  .text : {
    *(.text*)
    . = ALIGN(8);
  } > RAM AT> ROM
  _text_start = ADDR(.text);
  _text_end   = ADDR(.text) + SIZEOF(.text);
  _text_load = LOADADDR(.text);

  . = ALIGN(8);
  .rodata : {
    *(.rodata*)
    . = ALIGN(8);
  } > RAM AT> ROM
  _rodata_start = ADDR(.rodata);
  _rodata_end   = ADDR(.rodata) + SIZEOF(.rodata);
  _rodata_load = LOADADDR(.rodata);

  . = ALIGN(8);
  .data : {
    *(.data*)
    *(.sdata*)
    . = ALIGN(8);
  } > RAM AT> ROM
  _data_start = ADDR(.data);
  _data_end   = ADDR(.data) + SIZEOF(.data);
  _data_load = LOADADDR(.data);

  . = ALIGN(8);
  .bss (NOLOAD) : {
    *(.bss*)
    *(.sbss*)
    . = ALIGN(8);
  } > RAM
  _bss_start = ADDR(.bss);
  _bss_end   = ADDR(.bss) + SIZEOF(.bss);

  _heap_start = ALIGN(8);
  _heap_end   = _ram_end;

  _stack_pointer = _ram_end;
}
