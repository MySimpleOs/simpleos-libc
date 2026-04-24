#pragma once

#include <stdint.h>

/* Keep these numbers aligned with the kernel dispatcher
 * (simpleos-kernel: src/arch/x86_64/syscall.c). */
enum {
    SYS_READ    = 0,
    SYS_WRITE   = 1,
    SYS_OPEN    = 2,
    SYS_CLOSE   = 3,
    SYS_EXIT    = 60,
    SYS_READDIR = 89,
    /* DSP1 display server — kernel arch/x86_64/syscall.c must match. */
    SYS_DSP_SURFACE_SUBMIT       = 502,
    SYS_DSP_SURFACE_WITHDRAW     = 503,
    SYS_DSP_SURFACE_PLACE        = 504,
    SYS_DSP_SURFACE_DAMAGE_FULL  = 505,
};

/* Raw syscall helper. Registers are set per the Linux-style x86_64 SYSCALL
 * ABI: rax=number, rdi/rsi/rdx/r10/r8/r9 = args 1..6. Return value in rax. */
long syscall(long number, long a1, long a2, long a3, long a4, long a5, long a6);
