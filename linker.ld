/* Memory map for QEMU mps2-an385 */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

_estack = ORIGIN(RAM) + LENGTH(RAM);   /* initial SP = top of RAM */

SECTIONS
{
  .text :
  {
    KEEP(*(.vectors))    /* vector table FIRST, so it lands at address 0 */
    *(.text*)            /* code */
    *(.rodata*)          /* constants */
    . = ALIGN(4);
  } > FLASH

  .data :
  {
    . = ALIGN(4);
    _sdata = .;          /* start of .data in RAM */
    *(.data*)
    . = ALIGN(4);
    _edata = .;          /* end of .data in RAM */
  } > RAM AT > FLASH     /* runs from RAM, stored in FLASH */
  _sidata = LOADADDR(.data);   /* where .data's values sit in flash */

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > RAM
}
