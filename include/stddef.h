#pragma once

typedef unsigned long size_t;
typedef   signed long ssize_t;
typedef   signed long ptrdiff_t;

#ifndef NULL
#define NULL ((void *) 0)
#endif

#define offsetof(type, member) __builtin_offsetof(type, member)
