#ifndef SLOTH_TYPES_H
#define SLOTH_TYPES_H

#include <limits.h>

#if CHAR_BIT != 8
#error "Sloth requires 8-bit bytes"
#endif

#if SHRT_MAX != 32767
#error "Sloth requires a 16-bit short"
#endif

typedef signed char i8;
typedef unsigned char u8;
typedef short i16;
typedef unsigned short u16;

#if INT_MAX == 2147483647
typedef int i32;
typedef unsigned int u32;
#elif LONG_MAX == 2147483647
typedef long i32;
typedef unsigned long u32;
#else
#error "Sloth requires a 32-bit int or long"
#endif

#endif
