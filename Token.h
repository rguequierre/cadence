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
    // * Single byte tokens
    //
    TOK_EOT     = 0,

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
    uint8           col;
    uint8           width;
    uint8           len;
    bool            valid;
}
TokenIterator;

// * tkType
//
Token tkType(TokenIterator const it[static 1]);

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
    uint8         col
);

// * tkNextInner
//
bool tkNextInner(TokenIterator it[static 1]);

// * tkNext
//
bool tkNext(TokenIterator it[static 1]);

