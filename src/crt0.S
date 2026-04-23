/* C runtime startup. Linker script places this symbol at the very top of
 * .text so entry == 0x400000. We zero BSS, call main(), pass its return
 * value to _exit(). */

.section .text._start
.global _start
_start:
    /* Zero out the BSS range between __bss_start and __bss_end.
     * crt0 runs with whatever rsp the kernel handed us — fine for rep stos. */
    leaq    __bss_start(%rip), %rdi
    leaq    __bss_end(%rip),   %rcx
    subq    %rdi, %rcx
    xorl    %eax, %eax
    cld
    rep stosb

    /* main() takes no args today; fill argc=0/argv=NULL/envp=NULL for the
     * day we pass them. */
    xorl    %edi, %edi
    xorl    %esi, %esi
    xorl    %edx, %edx
    call    main

    /* pass main's rax through to _exit */
    movl    %eax, %edi
    call    _exit

    /* _exit is noreturn — but belt-and-braces */
1:  hlt
    jmp     1b
