ENTRY(_start)
MEMORY {
  rom   (rx)  : ORIGIN = 0x08000000, LENGTH = 32M
  iwram (rwx) : ORIGIN = 0x03000000, LENGTH = 32K
  ewram (rwx) : ORIGIN = 0x02000000, LENGTH = 256K
}
SECTIONS {
  . = ORIGIN(rom);
  .gba_header : { KEEP(*(.gba_header)) } > rom
  /* Hot game code is copied to 32-bit IWRAM by crt0 for full-speed rendering. */
  .iwram : {
    __code_start = .;
    __code_lma = LOADADDR(.iwram);
    build/gfx.o(.text .text.*)
    build/main.o(.text .text.*)
    . = ALIGN(4);
    __code_end = .;
  } > iwram AT > rom
  .text : { build/crt0.o(.text) *(.text*) *(.rodata*) . = ALIGN(4); } > rom
  . = ALIGN(4);
  __data_lma = LOADADDR(.data);
  .data : { __data_start = .; *(.data*) . = ALIGN(4); __data_end = .; } > iwram AT > rom
  .bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > iwram
}
