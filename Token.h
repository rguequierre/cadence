//
// Token.h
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
#include <PascalString.h>

//===-----------------------------------------------------------------------===
// * Token
//===-----------------------------------------------------------------------===

typedef enum Token : uint8
{
    // * zero-length tokens
    //
    TOK_INVALID = 0,
    TOK_EOT     = 1,

    // * single byte tokens
    //
    //   TBD

    // * Multi-byte tokens
    //
    TOK_INT     = 0x80, // + len + [text]

    // * Two byte tokens
    //
    TOK_SPACE   = 0xff, // + # of spaces
}
Token;

// * isWhiteSpace
//
bool isWhiteSpace(Token type);

//===-----------------------------------------------------------------------===
// * TokenIterator
//===-----------------------------------------------------------------------===

typedef struct TokenIterator
{
    uint8 const*    p;
    uint8 const*    end;
    Token           type;
    uint16          len;
    uint            col;
    uint            width;
}
TokenIterator;

// * tkStr
//
PascalString const* tkStr(TokenIterator const it[static 1]);

// * tkIsEnd
//
bool tkIsEnd(TokenIterator const it[static 1]);

// * tkInit
//
bool tkInit
(
    TokenIterator it[static 1],
    uint8 const*  tk,
    uint8 const*  end,
    uint          col
);

// * tkNextInner
//
bool tkNextInner(TokenIterator it[static 1]);

// * tkNext
//
bool tkNext(TokenIterator it[static 1]);

//===-----------------------------------------------------------------------===
//
// * TokenStream
//
//===-----------------------------------------------------------------------===

typedef struct TokenStream
{
    uint32  capacity;   // Allocation size minus 8 bytes of this header
    uint32  length;     // Number of bytes used
    uint8   data[];
}
TokenStream;

static_assert( 4 == alignof(TokenStream) );
static_assert( 8 ==  sizeof(TokenStream) );

//===-----------------------------------------------------------------------===
// * TokenStream allocation/deallocation
//===-----------------------------------------------------------------------===

// * deallocTokenStream
//
[[nodiscard]] TokenStream* deallocTokenStream(TokenStream* tokStrm);

// * allocTokenStream
//
[[nodiscard]] TokenStream* allocTokenStream(void);

// * reallocTokenStream
//
[[nodiscard]] TokenStream* reallocTokenStream(TokenStream** pTokStrm);

//===-----------------------------------------------------------------------===
// * TokenStream accessors
//===-----------------------------------------------------------------------===

// * tokStrmBegin
//
uint8 const* tokStrmBegin(TokenStream const* tokStrm);

// * tokStrmEnd
//
uint8 const* tokStrmEnd(TokenStream const* tokStrm);

//===-----------------------------------------------------------------------===
// * TokenStream utilities
//===-----------------------------------------------------------------------===

// * tokStrmIterate
//
bool tokStrmIterate(TokenStream const* tokStrm, TokenIterator* it);

// * tokStrmReset
//
void tokStrmReset(TokenStream* tokStrm);

//===-----------------------------------------------------------------------===
// * TokenStream writing
//===-----------------------------------------------------------------------===

// * tokStrmLiteral
//
bool tokStrmLiteral
(
    TokenStream**       pTokStrm,
    Token               type,
    char const* const   tokBegin,
    char const* const   tokEnd
);

// * tokStrmSpace
//
bool tokStrmSpace
(
    TokenStream**       pTokStrm,
    Token               type,
    char const* const   tokBegin,
    char const* const   tokEnd
);

// * tokStrmToken
//
void tokStrmToken(TokenStream** pTokStrm, Token type);

//===-----------------------------------------------------------------------===
// * printTokens
//===-----------------------------------------------------------------------===

bool printTokens(TokenStream const* tokStrm);

