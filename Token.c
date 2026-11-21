//
// Token.c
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

#include <Token.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//===-----------------------------------------------------------------------===
// * Token
//===-----------------------------------------------------------------------===

// * isWhiteSpace
//
bool isWhiteSpace(Token type)
{
    return TOK_SPACE == type;
}

//===-----------------------------------------------------------------------===
// * TokenIterator
//===-----------------------------------------------------------------------===

// * tkIsWhiteSpace
//
bool tkIsWhiteSpace(TokenIterator const it[static 1])
{
    return isWhiteSpace(it->type);
}

// * tkStr
//
PascalString const* tkStr(TokenIterator const it[static 1])
{
    assert( TOK_INT == it->type );

    return (PascalString const*)(it->p + 1);
}

// * tkIsEnd
//
bool tkIsEnd(TokenIterator const it[static 1])
{
    return ( it->end <= it->p );
}

// * tkInit
//
bool tkInit
(
    TokenIterator it[static 1],
    uint8 const*  tk,
    uint8 const*  end,
    uint          col
)
{
    it->p     = tk;
    it->end   = end;
    it->type  = TOK_INVALID;
    it->len   = 0;
    it->col   = col;
    it->width = 0;

    if ( end < tk )
    {
        puts("! tkInit: end < tk\n");
        return false;
    }

    if ( tk == end )
    {
        it->type = TOK_EOT;
        return true;
    }

    auto const type = tk[0];

    if ( isWhiteSpace(type) )
    {
        if ( end < tk + 2 ) {
            puts("! Invalid SPACE encoding\n");
            return false;
        }

        it->type  = type;
        it->len   = 2;
        it->width = tk[1];
    }
    else if ( TOK_INT == type )
    {
        if ( end < tk + 3 || end < tk + 2 + tk[1] ) {
            puts("! Invalid INT encoding\n");
            return false;
        }

        it->type  = type;
        it->width = tk[1];
        it->len   = 2 + it->width;
    }
    else
    {
        switch ( type )
        {
            case '+':
            case '-':
            case '*':
            case '/':

                it->type  = type;
                it->len   = 1;
                it->width = 1;

                break;

            default:
                printf("! Invalid token type: %d\n\n", (int)type);
                return false;
        }
    }

    return true;
}

// * tkNextInner
//
bool tkNextInner(TokenIterator it[static 1])
{
    if ( tkIsEnd(it) ) {
        return false;
    }

    return tkInit( it, it->p + it->len, it->end,
                   it->col + it->width );
}

// * tkNext
//
bool tkNext(TokenIterator it[static 1])
{
    if ( !tkNextInner(it) ) {
        return false;
    }

    if ( !tkIsWhiteSpace(it) ) {
        return true;
    }

    if ( !tkNextInner(it) ) {
        return false;
    }

    assert( !tkIsWhiteSpace(it) );

    return !tkIsWhiteSpace(it);
}

//===-----------------------------------------------------------------------===
//
// * TokenStream
//
//===-----------------------------------------------------------------------===

// * deallocTokenStream
//
[[nodiscard]] TokenStream* deallocTokenStream(TokenStream* tokStrm)
{
    free(tokStrm);

    return nullptr;
}

// * allocTokenStream
//
[[nodiscard]] TokenStream* allocTokenStream(void)
{
    // * Start with common size for memory pages, but not the value
    //   returned by getpagesize(), because it is impossible to know
    //   if someone might some day decide to use large pages
    //
    //   Use allocation functions that exit on failure -
    //   a non-recoverable situation
    //
    uint32 const defaultSize = 4096;
    TokenStream* tokStrm     = alloc_(defaultSize);

    tokStrm->capacity = defaultSize - sizeof(TokenStream);
    tokStrm->length   = 0;

    return tokStrm;
}

// * reallocTokenStream
//
[[nodiscard]] TokenStream* reallocTokenStream(TokenStream** pTokStrm)
{
    TokenStream* tokStrm     = *pTokStrm;
    uint32 const currentSize = sizeof(TokenStream) + tokStrm->capacity;

    if ( UINT32_MAX / 2 < currentSize )
    {
        fprintf(stderr, "! Token stream too large to reallocate\n\n");
        exit(EXIT_FAILURE);
    }

    uint32 const newSize = currentSize * 2;

    tokStrm = realloc_(tokStrm, newSize);

    tokStrm->capacity = newSize - sizeof(TokenStream);
    *pTokStrm         = tokStrm;

    return tokStrm;
}

//===-----------------------------------------------------------------------===
// * TokenStream accessors
//===-----------------------------------------------------------------------===

// * tokStrmBegin
//
uint8 const* tokStrmBegin(TokenStream const* tokStrm)
{
    return tokStrm->data;
}

// * tokStrmEnd
//
uint8 const* tokStrmEnd(TokenStream const* tokStrm)
{
    return tokStrm->data + tokStrm->length;
}

//===-----------------------------------------------------------------------===
// * TokenStream utilities
//===-----------------------------------------------------------------------===

// * tokStrmIterate
//
bool tokStrmIterate(TokenStream const* tokStrm, TokenIterator* it)
{
    return tkInit(it, tokStrmBegin(tokStrm), tokStrmEnd(tokStrm), 0);
}

// * tokStrmReset
//
void tokStrmReset(TokenStream* tokStrm)
{
    tokStrm->length = 0;
}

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
)
{
    assert( tokBegin < tokEnd );

    if ( tokEnd <= tokBegin )
    {
        fprintf(stderr, "! Logic error: tokStrmLiteral: end <= begin\n\n");
        exit(EXIT_FAILURE);
    }

    // * Validate length
    //
    ulong const tokLength = tokEnd - tokBegin;

    if ( UINT8_MAX < tokLength )
    {
        return false;
    }

    // * Ensure capacity (and exit on realloc failure)
    //
    TokenStream* tokStrm      = *pTokStrm;
    ulong const  encodeLength = 2 + tokLength;

    if ( tokStrm->capacity - tokStrm->length < encodeLength )
    {
        tokStrm = reallocTokenStream(pTokStrm);
    }

    // * Encode
    //
    uint8* p = tokStrm->data + tokStrm->length;

    p[0] = type;
    p[1] = (uint8)tokLength;

    memcpy(p+2, tokBegin, tokLength);

    tokStrm->length += encodeLength;

    return true;
}

// * tokStrmSpace
//
bool tokStrmSpace
(
    TokenStream**       pTokStrm,
    Token               type,
    char const* const   tokBegin,
    char const* const   tokEnd
)
{
    assert( tokBegin < tokEnd );

    if ( tokEnd <= tokBegin )
    {
        fprintf(stderr, "! Logic error: tokStrmSpace: end <= begin\n\n");
        exit(EXIT_FAILURE);
    }

    // * Validate width
    //
    ulong const tokWidth = tokEnd - tokBegin;

    if ( UINT8_MAX < tokWidth )
    {
        return false;
    }

    // * Ensure capacity (and exit on realloc failure)
    //
    TokenStream* tokStrm      = *pTokStrm;
    ulong const  encodeLength = 2;

    if ( tokStrm->capacity - tokStrm->length < encodeLength )
    {
        tokStrm = reallocTokenStream(pTokStrm);
    }

    // * Encode
    //
    uint8* p = tokStrm->data + tokStrm->length;

    p[0] = type;
    p[1] = (uint8)tokWidth;

    tokStrm->length += encodeLength;

    return true;
}

// * tokStrmToken
//
void tokStrmToken(TokenStream** pTokStrm, Token type)
{
    // * Ensure capacity (and exit on realloc failure)
    //
    TokenStream* tokStrm      = *pTokStrm;
    ulong const  encodeLength = 1;

    if ( tokStrm->capacity - tokStrm->length < encodeLength )
    {
        tokStrm = reallocTokenStream(pTokStrm);
    }

    // * Encode
    //
    uint8* p = tokStrm->data + tokStrm->length;

    p[0] = type;

    tokStrm->length += encodeLength;
}

//===-----------------------------------------------------------------------===
// * printTokens
//===-----------------------------------------------------------------------===

static void printSpace_(uint width)
{
    for ( uint ii = 0; ii < width; ++ii )
    {
        putchar(' ');
    }
}

bool printTokens(TokenStream const* tokStrm)
{
    TokenIterator it = {};

    if ( !tokStrmIterate(tokStrm, &it) )
    {
        puts("! Invalid token stream\n");
        return false;
    }

    printSpace_(2);

    while ( !tkIsEnd(&it) )
    {
        switch ( it.type )
        {
            case TOK_SPACE:

                printSpace_(it.width);
                break;

            case TOK_INT:

                printPStr( tkStr(&it) );
                break;

            default:

                putchar( it.type );
                break;
        }

        if ( !tkNextInner(&it) )
        {
            puts("! Invalid token encoding\n");
            return false;
        }
    }

    assert( TOK_EOT == it.type && it.p == it.end );

    puts("\n");

    return true;
}

