//
// IR.h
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

#include <Common.h>

//===-----------------------------------------------------------------------===
//
// * Operator
//
//===-----------------------------------------------------------------------===

typedef enum Operator : uint8
{
    // * Zero-length operators
    //
    OP_INVALID  = 0,
    OP_END      = 1,

    // * Single byte operators
    //
    OP_SINGLE_BYTE_BEGIN = 2,

    // * Single byte operators - unary
    //
    OP_NEGATE   = 2,

    // * Single byte operators - binary
    //
    OP_BINARY_BEGIN = 3,

    OP_ADD      = 3,
    OP_SUB      = 4,
    OP_MUL      = 5,
    OP_DIV      = 6,

    OP_BINARY_END      = 7,
    OP_SINGLE_BYTE_END = OP_BINARY_END,

    // * Multi-byte operators
    //
    OP_LI       = 0x80, // + 4-byte BE integer
}
Operator;

//===-----------------------------------------------------------------------===
//
// * OpIterator
//
//===-----------------------------------------------------------------------===

typedef struct OpIterator
{
    uint8 const*    p;
    uint8 const*    end;
    Operator        type;
    uint16          len;
}
OpIterator;

// * opVal
//
int32 opVal(OpIterator const* it);

// * opIsEnd
//
bool opIsEnd(OpIterator const* it);

// * opInit
//
bool opInit
(
    OpIterator*  it,
    uint8 const* op,
    uint8 const* end
);

// * opNext
//
bool opNext(OpIterator* it);

//===-----------------------------------------------------------------------===
//
// * IRStream
//
//===-----------------------------------------------------------------------===

typedef struct IRStream
{
    uint32  capacity;   // Allocation size minus 8 bytes of this header
    uint32  length;     // Number of bytes used
    uint8   data[];
}
IRStream;

static_assert( 4 == alignof(IRStream) );
static_assert( 8 ==  sizeof(IRStream) );

//===-----------------------------------------------------------------------===
// * IRStream allocation/deallocation
//===-----------------------------------------------------------------------===

// * deallocIRStream
//
[[nodiscard]] IRStream* deallocIRStream(IRStream* irStrm);

// * allocIRStream
//
[[nodiscard]] IRStream* allocIRStream(void);

// * reallocIRStream
//
[[nodiscard]] IRStream* reallocIRStream(IRStream* irStrm);

//===-----------------------------------------------------------------------===
// * IRStream accessors
//===-----------------------------------------------------------------------===

// * irStrmBegin
//
uint8 const* irStrmBegin(IRStream const* irStrm);

// * irStrmEnd
//
uint8 const* irStrmEnd(IRStream const* irStrm);

//===-----------------------------------------------------------------------===
// * IRStream utilities
//===-----------------------------------------------------------------------===

// * irStrmIterate
//
bool irStrmIterate(IRStream const* irStrm, OpIterator* it);

// * irStrmReset
//
void irStrmReset(IRStream* irStrm);

//===-----------------------------------------------------------------------===
// * IRStream writing
//===-----------------------------------------------------------------------===

// * isStrmImmediate
//
bool irStrmImmediate(IRStream** pIRStrm, int32 imm);

// * irStrmOp
//
bool irStrmOp(IRStream** pIRStrm, Operator op);

