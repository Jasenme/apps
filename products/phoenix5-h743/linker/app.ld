/* Phoenix5 STM32H743 裸片链接脚本（按决策 L1：FLASH 起始 0x08000000，2MB）。 */
ENTRY(Reset_Handler)

_system_stack_size = 0x800;

MEMORY
{
  FLASH (rx)            : ORIGIN = 0x08000000, LENGTH = 2048K
  DTCMRAM (xrw)         : ORIGIN = 0x20000000, LENGTH = 128K
  RAM_D1 (xrw)          : ORIGIN = 0x24000000, LENGTH = 512K
  RAM_D2 (xrw)          : ORIGIN = 0x30000000, LENGTH = 256K
  RAM_D3 (xrw)          : ORIGIN = 0x38000000, LENGTH = 64K
  ITCMRAM (xrw)         : ORIGIN = 0x00000000, LENGTH = 64K
  RxDecripSection (rw)  : ORIGIN = 0x30040000, LENGTH = 32K
  TxDecripSection (rw)  : ORIGIN = 0x30040060, LENGTH = 32K
  RxArraySection (rw)   : ORIGIN = 0x30040200, LENGTH = 32K
}

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    _stext = .;
    KEEP(*(.isr_vector))

    . = ALIGN(4);
    KEEP(*(.entry))
    *(.text)
    *(.text*)
    *(.rodata)
    *(.rodata*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)
    *(.gnu.linkonce.t*)

    /* FinSH shell 符号表 */
    . = ALIGN(4);
    __fsymtab_start = .;
    KEEP(*(FSymTab))
    __fsymtab_end = .;

    . = ALIGN(4);
    __vsymtab_start = .;
    KEEP(*(VSymTab))
    __vsymtab_end = .;

    /* RT-Thread 组件自动初始化表 */
    . = ALIGN(4);
    __rt_init_start = .;
    KEEP(*(SORT(.rti_fn*)))
    __rt_init_end = .;

    /* C++ 全局构造函数表 */
    . = ALIGN(4);
    PROVIDE(__ctors_start__ = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array))
    PROVIDE(__ctors_end__ = .);

    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  .preinit_array :
  {
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array*))
    PROVIDE_HIDDEN(__preinit_array_end = .);
  } >FLASH

  .init_array :
  {
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN(__init_array_end = .);
  } >FLASH

  .fini_array :
  {
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array*))
    PROVIDE_HIDDEN(__fini_array_end = .);
  } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    *(.gnu.linkonce.d*)
    *(.RamFunc)
    *(.RamFunc*)

    PROVIDE(__dtors_start__ = .);
    KEEP(*(SORT(.dtors.*)))
    KEEP(*(.dtors))
    PROVIDE(__dtors_end__ = .);

    . = ALIGN(4);
    _edata = .;
  } >RAM_D1 AT> FLASH

  .stack :
  {
    . = ALIGN(4);
    _sstack = .;
    . = . + _system_stack_size;
    . = ALIGN(4);
    _estack = .;
  } >RAM_D1

  . = ALIGN(4);
  __bss_start = .;
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM_D1
  __bss_end = .;
  _end = .;

  .RAM_D2 (NOLOAD) : ALIGN(4)
  {
    *(.RAM_D2)
    *(.RAM_D2.*)
    . = ALIGN(4);
    __RAM_D2_free__ = .;
  } >RAM_D2

  .RxDecripSection (NOLOAD) : ALIGN(4)
  {
    *(.RxDecripSection)
    *(.RxDecripSection.*)
    . = ALIGN(4);
    __RxDecripSection_free__ = .;
  } >RxDecripSection

  .TxDecripSection (NOLOAD) : ALIGN(4)
  {
    *(.TxDecripSection)
    *(.TxDecripSection.*)
    . = ALIGN(4);
    __TxDecripSection_free__ = .;
  } >TxDecripSection

  .RxArraySection (NOLOAD) : ALIGN(4)
  {
    *(.RxArraySection)
    *(.RxArraySection.*)
    . = ALIGN(4);
    __RxArraySection_free__ = .;
  } >RxArraySection

  .ram_DTCMRAM (NOLOAD) : ALIGN(4)
  {
    PROVIDE(__start_ram_DTCMRAM = .);
    *(.ram.$DTCMRAM)
    *(.ram.$DTCMRAM.*)
    . = ALIGN(. != 0 ? 4 : 1);
    PROVIDE(__end_ram_DTCMRAM = .);
  } >DTCMRAM

  .noinit_DTCMRAM (NOLOAD) : ALIGN(4)
  {
    PROVIDE(__start_noinit_DTCMRAM = .);
    *(.noinit.$DTCMRAM)
    *(.noinit.$DTCMRAM.*)
    . = ALIGN(4);
    PROVIDE(__end_noinit_DTCMRAM = .);
  } >DTCMRAM
}
