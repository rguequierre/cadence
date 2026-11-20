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
#include <stdio.h>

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

// * tkType
//
Token tkType(TokenIterator const it[static 1])
{
    return it->p[0];
}

// * tkIsWhiteSpace
//
bool tkIsWhiteSpace(TokenIterator const it[static 1])
{
    return isWhiteSpace( tkType(it) );
}

// * tkStr
//
PascalString const* tkStr(TokenIterator const it[static 1])
{
    assert( it->valid && TOK_INT == tkType(it) );

    return (PascalString const*)(it->p + 1);
}

// * tkIsEnd
//
bool tkIsEnd(TokenIterator const it[static 1])
{
    return ( it->end <= it->p || TOK_EOT == tkType(it) );
}

// * tkInit
//
bool tkInit
(
    TokenIterator it[static 1],
    uint8 const*  tk,
    uint8 const*  end,
    uint8         col
)
{
    it->p    = tk;
    it->end   = end;
    it->col   = col;
    it->width = 0;
    it->len   = 0;
    it->valid = false;

    if ( end <= tk ) {
        return false;
    }

    auto const type = tk[0];

    if ( isWhiteSpace(type) )
    {
        if ( end < tk + 2 ) {
            puts("! Invalid SPACE encoding\n");
            return false;
        }

        it->width = tk[1];
        it->len   = 2;
        it->valid = true;
    }
    else if ( TOK_INT == type )
    {
        if ( end < tk + 3 || end < tk + 2 + tk[1] ) {
            return false;
        }

        it->width = tk[1];
        it->len   = 2 + it->width;
        it->valid = true;
    }
    else
    {
        switch ( type )
        {
            case '+':
            case '-':
            case '*':
            case '/':
            case TOK_EOT:

                it->width = 1;
                it->len   = 1;
                it->valid = true;

                break;

            default:
                return false;
        }
    }

    return it->valid;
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

