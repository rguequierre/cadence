//
// Common.c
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

#include <Common.h>

#include <stdio.h>
#include <stdlib.h>

//===-----------------------------------------------------------------------===
// * Allocation: exit() on failure
//===-----------------------------------------------------------------------===

void* alloc_(ulong size)
{
    auto ptr = malloc(size);

    if ( nullptr == ptr )
    {
        fprintf(stderr, "! Allocation failed\n\n");
        exit(EXIT_FAILURE);
    }

    return ptr;
}

void* realloc_(void* p, ulong newSize)
{
    auto ptr = realloc(p, newSize);

    if ( nullptr == ptr )
    {
        fprintf(stderr, "! Reallocation failed\n\n");
        exit(EXIT_FAILURE);
    }

    return ptr;
}

