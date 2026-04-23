/* SimpleOS userland linker script. Produces a flat ELF whose raw byte
 * extraction (objcopy -O binary) is ready to be loaded at 0x400000 without
 * a per-process loader. */

OUTPUT_FORMAT(elf64-x86-64)
ENTRY(_start)

SECTIONS
{
    . = 0x400000;

    /* _start must be at offset 0 so the kernel can treat the binary as a
     * raw blob and jump to its base address. */
    .text : {
        KEEP(*(.text._start))
        *(.text .text.*)
    }

    . = ALIGN(16);
    .rodata : {
        *(.rodata .rodata.*)
    }

    . = ALIGN(16);
    .data : {
        *(.data .data.*)
    }

    . = ALIGN(16);
    __bss_start = .;
    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    }
    __bss_end = .;

    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
        *(.comment)
    }
}
