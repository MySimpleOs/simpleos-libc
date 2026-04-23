#include <sys/syscall.h>

/* Bridges C's SysV ABI (args: rdi rsi rdx rcx r8 r9) to the syscall ABI
 * (args: rdi rsi rdx r10 r8 r9) by moving rcx → r10 before the syscall
 * instruction. The rax return value comes back in rax untouched. */
long syscall(long number, long a1, long a2, long a3, long a4, long a5, long a6) {
    long ret;
    register long r10 __asm__("r10") = a4;
    register long r8  __asm__("r8")  = a5;
    register long r9  __asm__("r9")  = a6;
    __asm__ volatile (
        "syscall"
        : "=a"(ret)
        : "0"(number), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9)
        : "rcx", "r11", "memory"
    );
    return ret;
}
