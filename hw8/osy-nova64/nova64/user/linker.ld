OUTPUT_FORMAT("elf64-x86-64")
OUTPUT_ARCH("i386:x86-64")
ENTRY(_start)

PHDRS
{
	text    PT_LOAD FLAGS(5);
	data    PT_LOAD FLAGS(6);
}

SECTIONS
{
    /* Must match USER_STACK_TOP in the kernel (kern/inc/x86_64/memory.hpp) */
    stack_top = 0x7ffffffff000;

    /* Standard x86-64 base address. Code and data must stay below 2 GiB
       because gcc uses the small code model by default. */
    . =  0x400000;
    . += SIZEOF_HEADERS;

    .text :
    {
        *(.text*);
        *(.rodata*);
    } : text

    . = ALIGN(0x1000);

    .data  :
    {
        BYTE(0x42);
        *(.data*);
    } : data

    .bss :
    {
        *(.bss*);
        *(COMMON);
        PROVIDE (BSS_E = .);
    } : data

    /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame*) *(.gnu_debuglink) *(.gnu.lto_*) }
}
