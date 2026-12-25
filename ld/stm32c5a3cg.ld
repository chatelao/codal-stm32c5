/* Linker script for STMicroelectronics STM32C5A3CG on Seeed Studio XIAO STM32C5
 * Internal Flash: 1 MB @ 0x08000000; TinyUF2 bootloader occupies 0x08000000..0x08007FFF (32 KB)
 * Application Flash: 992 KB @ 0x08008000
 * Internal SRAM: 256 KB @ 0x20000000
 */

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08008000, LENGTH = 992K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 256K
}

__StackTop = ORIGIN(RAM) + LENGTH(RAM);
PROVIDE(__stack = __StackTop);
PROVIDE(_estack = __StackTop);

ENTRY(Reset_Handler)

SECTIONS
{
    .text :
    {
        . = ALIGN(8);
        KEEP(*(.isr_vector))
        *(.text*)
        KEEP(*(.init))
        KEEP(*(.fini))
        *crtbegin.o(.ctors)
        *crtbegin?.o(.ctors)
        *(EXCLUDE_FILE(*crtend?.o *crtend.o) .ctors)
        *(SORT(.ctors.*))
        *(.ctors)
        *crtbegin.o(.dtors)
        *crtbegin?.o(.dtors)
        *(EXCLUDE_FILE(*crtend?.o *crtend.o) .dtors)
        *(SORT(.dtors.*))
        *(.dtors)
        *(.rodata*)
        KEEP(*(.eh_frame*))
        . = ALIGN(8);
    } > FLASH

    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > FLASH

    __exidx_start = .;
    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > FLASH
    __exidx_end = .;

    . = ALIGN(4);
    __etext = .;

    .data : AT (__etext)
    {
        __data_start__ = .;
        *(vtable)
        *(.data*)
        *(.data.ramfuncs*)
        . = ALIGN(4);
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array))
        PROVIDE_HIDDEN(__preinit_array_end = .);
        . = ALIGN(4);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        PROVIDE_HIDDEN(__init_array_end = .);
        . = ALIGN(4);
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array))
        PROVIDE_HIDDEN(__fini_array_end = .);
        . = ALIGN(4);
        __data_end__ = .;
    } > RAM

    .bss :
    {
        . = ALIGN(4);
        __bss_start__ = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end__ = .;
    } > RAM

    .heap (COPY) :
    {
        __HeapBase = .;
        __end__ = .;
        end = __end__;
        *(.heap*)
        __HeapLimit = .;
    } > RAM

    .stack_dummy (COPY) :
    {
        *(.stack*)
    } > RAM

    __StackLimit = __StackTop - SIZEOF(.stack_dummy);
    PROVIDE(__HeapLimit = __StackLimit);
}
