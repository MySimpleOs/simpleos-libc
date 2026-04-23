#pragma once

/* va_list / va_start / va_arg / va_end are compiler built-ins in freestanding
 * GCC, so we only need the aliases — no assembly, no x86-specific layout. */

typedef __builtin_va_list va_list;

#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_end(ap)         __builtin_va_end(ap)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_copy(dst, src)  __builtin_va_copy(dst, src)
