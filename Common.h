//
// Common.h
//
// Copyright (c) 2026 Robert Guequierre
//
// Permission to use, copy, modify, and/or distribute this software for any
// purpose with or without fee is hereby granted.
//  
// THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH
// REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY
// AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT,
// INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM
// LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR
// OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
// PERFORMANCE OF THIS SOFTWARE.
//

#pragma once

#include <limits.h>
#include <stddef.h>

//===-----------------------------------------------------------------------===
// * Expectations
//===-----------------------------------------------------------------------===

static_assert( CHAR_MAX == UCHAR_MAX );
static_assert( CHAR_BIT == 8 );

static_assert( 2 == sizeof(short) );
static_assert( 4 == sizeof(int) );
static_assert( sizeof(long) == sizeof(ptrdiff_t) );

//===-----------------------------------------------------------------------===
// * Types
//===-----------------------------------------------------------------------===

typedef   signed char   int8;
typedef unsigned char  uint8;

typedef   signed short  int16;
typedef unsigned short uint16;
typedef unsigned short ushort;

typedef   signed int    int32;
typedef unsigned int   uint32;
typedef unsigned int   uint;

typedef unsigned long  ulong;

//===-----------------------------------------------------------------------===
// * Utilities
//===-----------------------------------------------------------------------===

#define LEN(arr_) ( sizeof(arr_) / sizeof(arr_[0]) )

//===-----------------------------------------------------------------------===
// * Allocation: exit() on failure
//===-----------------------------------------------------------------------===

void* alloc_(ulong size);
void* realloc_(void* p, ulong newSize);

