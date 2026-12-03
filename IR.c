//
// IR.c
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

#include <IR.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

//===-----------------------------------------------------------------------===
//
// * OpIterator
//
//===-----------------------------------------------------------------------===

// * opVal
//
int32 opVal(OpIterator const* it)
{
    assert( OP_LI == it->type );

    int32 val =  it->p[1];
    val = (val << 8) | it->p[2];
    val = (val << 8) | it->p[3];
    val = (val << 8) | it->p[4];

    return val;
}

// * opIsEnd
//
bool opIsEnd(OpIterator const* it)
{
    return ( it->end <= it->p );
}

// * opInit
//
bool opInit
(
    OpIterator*  it,
    uint8 const* op,
    uint8 const* end
)
{
    assert( op <= end );

    it->p    = op;
    it->end  = end;
    it->type = OP_INVALID;
    it->len  = 0;

    if ( op == end )
    {
        it->type = OP_END;
        return true;
    }

    auto const type = op[0];

    if ( type < OP_SINGLE_BYTE_BEGIN )
    {
        return false;
    }
    else if ( type < OP_SINGLE_BYTE_END )
    {
        it->type = type;
        it->len  = 1;

        return true;
    }
    else if ( OP_LI == type )
    {
        if ( end < op + 5 ) {
            puts("! Invalid LI encoding\n");
            return false;
        }

        it->type = type;
        it->len  = 5;

        return true;
    }
    else
    {
        printf("! Invalid operator type: %d\n\n", (int)type);
        return false;
    }
}

// * opNext
//
bool opNext(OpIterator* it)
{
    if ( opIsEnd(it) ) {
        return false;
    }

    return opInit( it, it->p + it->len, it->end );
}

//===-----------------------------------------------------------------------===
//
// * IRStream
//
//===-----------------------------------------------------------------------===

// * deallocIRStream
//
[[nodiscard]] IRStream* deallocIRStream(IRStream* irStrm)
{
    free(irStrm);

    return nullptr;
}

// * allocIRStream
//
[[nodiscard]] IRStream* allocIRStream(void)
{
    // * Start with common size for memory pages, but not the value
    //   returned by getpagesize(), because it is impossible to know
    //   if someone might some day decide to use large pages
    //
    uint32 const defaultSize = 4096;
    IRStream*    irStrm      = malloc(defaultSize);

    irStrm->capacity = defaultSize - sizeof(IRStream);
    irStrm->length   = 0;

    return irStrm;
}

// * reallocIRStream
//
[[nodiscard]] IRStream* reallocIRStream(IRStream* irStrm)
{
    // * Validate new size
    //
    uint32 const currentSize = sizeof(IRStream) + irStrm->capacity;

    if ( UINT32_MAX / 2 < currentSize )
    {
        return nullptr;
    }

    // * Reallocate
    //
    uint32 const newSize = currentSize * 2;

    irStrm = realloc(irStrm, newSize);

    if ( nullptr == irStrm )
    {
        return nullptr;
    }

    // * Update capacity
    //
    irStrm->capacity = newSize - sizeof(IRStream);

    return irStrm;
}

//===-----------------------------------------------------------------------===
// * IRStream accessors
//===-----------------------------------------------------------------------===

// * irStrmBegin
//
uint8 const* irStrmBegin(IRStream const* irStrm)
{
    return irStrm->data;
}

// * irStrmEnd
//
uint8 const* irStrmEnd(IRStream const* irStrm)
{
    return irStrm->data + irStrm->length;
}

//===-----------------------------------------------------------------------===
// * IRStream utilities
//===-----------------------------------------------------------------------===

// * irStrmIterate
//
bool irStrmIterate(IRStream const* irStrm, OpIterator* it)
{
    return opInit( it, irStrmBegin(irStrm), irStrmEnd(irStrm) );
}

// * irStrmReset
//
void irStrmReset(IRStream* irStrm)
{
    irStrm->length = 0;
}

//===-----------------------------------------------------------------------===
// * IRStream writing
//===-----------------------------------------------------------------------===

// * verifyCapacity_
//
static IRStream* verifyCapacity_
(
    IRStream**  pIRStrm,
    uint32      appendSize
)
{
    auto irStrm = *pIRStrm;

    if ( appendSize <= irStrm->capacity - irStrm->length )
    {
        return irStrm;
    }

    irStrm = reallocIRStream(irStrm);

    if ( nullptr == irStrm )
    {
        puts("! Failed to resize IR stream\n");
        return nullptr;
    }

    *pIRStrm = irStrm;

    return irStrm;
}

// * VarInt
//
typedef union VarInt
{
    int32   s;
    uint32  u;
}
VarInt;

// * isStrmImmediate
//
bool irStrmImmediate(IRStream** pIRStrm, int32 imm)
{
    // * Ensure capacity
    //
    IRStream* irStrm = verifyCapacity_(pIRStrm, 5);

    if ( nullptr == irStrm )
    {
        return false;
    }

    // * Encode
    //
    uint8* p   = irStrm->data + irStrm->length;
    VarInt val = { .s = imm };

    p[0] = OP_LI;
    p[1] = (uint8)((val.u >> 24) & 0xFF);
    p[2] = (uint8)((val.u >> 16) & 0xFF);
    p[3] = (uint8)((val.u >>  8) & 0xFF);
    p[4] = (uint8)( val.u        & 0xFF);

    irStrm->length += 5;

    return true;
}

// * irStrmOp
//
bool irStrmOp(IRStream** pIRStrm, Operator op)
{
    assert( OP_SINGLE_BYTE_BEGIN <= op && op < OP_SINGLE_BYTE_END );

    // * Ensure capacity
    //
    IRStream* irStrm = verifyCapacity_(pIRStrm, 1);

    if ( nullptr == irStrm )
    {
        return false;
    }

    // * Encode
    //
    uint8* p = irStrm->data + irStrm->length;

    p[0] = op;

    irStrm->length += 1;

    return true;
}


