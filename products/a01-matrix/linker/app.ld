MEMORY
{
    CODE (rx) : ORIGIN = 0x08020000, LENGTH = 384k
    RAM1 (rw) : ORIGIN = 0x20000000, LENGTH = 128k - 128
    RAM2 (rw) : ORIGIN = 0x10000000, LENGTH = 64k
}

ENTRY(Reset_Handler)
_system_stack_size = 0x400;

SECTIONS
{
    .text :
    {
        . = ALIGN(4);
        _stext = .;
        KEEP(*(.isr_vector))
        . = ALIGN(4);
        *(.text)
        *(.text.*)
        *(.rodata)
        *(.rodata*)
        *(.glue_7)
        *(.glue_7t)
        *(.gnu.linkonce.t*)
        . = ALIGN(4);
        __fsymtab_start = .;
        KEEP(*(FSymTab))
        __fsymtab_end = .;
        . = ALIGN(4);
        __vsymtab_start = .;
        KEEP(*(VSymTab))
        __vsymtab_end = .;
        . = ALIGN(4);
        __rt_init_start = .;
        KEEP(*(SORT(.rti_fn*)))
        __rt_init_end = .;
        . = ALIGN(4);
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array))
        PROVIDE_HIDDEN(__preinit_array_end = .);
        . = ALIGN(4);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        PROVIDE_HIDDEN(__init_array_end = .);
        PROVIDE(__ctors_start__ = __init_array_start);
        PROVIDE(__ctors_end__ = __init_array_end);
        /* --gc-sections 会回收 crtn.o 的返回尾段；必须与 crti.o 序言一起保留。 */
        . = ALIGN(4);
        KEEP(*(.init))
        . = ALIGN(4);
        KEEP(*(.fini))
        . = ALIGN(4);
        _etext = .;
    } > CODE = 0

    __exidx_start = .;
    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        _sidata = .;
    } > CODE
    __exidx_end = .;

    .data : AT (_sidata)
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data.*)
        *(.gnu.linkonce.d*)
        . = ALIGN(4);
        _edata = .;
    } > RAM1

    .stack :
    {
        . = ALIGN(8);
        _sstack = .;
        . = . + _system_stack_size;
        . = ALIGN(8);
        _estack = .;
    } > RAM1

    __bss_start = .;
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        *(.bss.init)
    } > RAM1
    __bss_end = .;
    _end = .;

    /* SDK_TRACE_POSTMORTEM_BEGIN */
    .trace_postmortem_state 0x10000000 (NOLOAD) :
    {
        trace_postmortem_state_start = .;
        . = . + 2k;
        trace_postmortem_state_end = .;
    } > RAM2

    .trace_postmortem_snapshot 0x10000800 (NOLOAD) :
    {
        trace_postmortem_snapshot_start = .;
        . = . + 6k;
        trace_postmortem_snapshot_end = .;
    } > RAM2

    .trace_postmortem_early_stack 0x10002000 (NOLOAD) :
    {
        trace_postmortem_early_stack_start = .;
        . = . + 2k;
        trace_postmortem_early_stack_top = .;
    } > RAM2
    /* SDK_TRACE_POSTMORTEM_END */

    /* MCOREDUMP_BEGIN */
    .noinit 0x10000000 (NOLOAD) :
    {
        __noinit_start__ = .;
        *(.noinit)
        *(.noinit.*)
        . = ALIGN(4);
        __noinit_end__ = .;
    } > RAM2
    /* MCOREDUMP_END */

    .stab 0 : { *(.stab) }
    .stabstr 0 : { *(.stabstr) }
    .stab.excl 0 : { *(.stab.excl) }
    .stab.exclstr 0 : { *(.stab.exclstr) }
    .stab.index 0 : { *(.stab.index) }
    .stab.indexstr 0 : { *(.stab.indexstr) }
    .comment 0 : { *(.comment) }
    .debug 0 : { *(.debug) }
    .line 0 : { *(.line) }
    .debug_srcinfo 0 : { *(.debug_srcinfo) }
    .debug_sfnames 0 : { *(.debug_sfnames) }
    .debug_aranges 0 : { *(.debug_aranges) }
    .debug_pubnames 0 : { *(.debug_pubnames) }
    .debug_info 0 : { *(.debug_info .gnu.linkonce.wi.*) }
    .debug_abbrev 0 : { *(.debug_abbrev) }
    .debug_line 0 : { *(.debug_line) }
    .debug_frame 0 : { *(.debug_frame) }
    .debug_str 0 : { *(.debug_str) }
    .debug_loc 0 : { *(.debug_loc) }
    .debug_macinfo 0 : { *(.debug_macinfo) }
    .debug_weaknames 0 : { *(.debug_weaknames) }
    .debug_funcnames 0 : { *(.debug_funcnames) }
    .debug_typenames 0 : { *(.debug_typenames) }
    .debug_varnames 0 : { *(.debug_varnames) }
}
