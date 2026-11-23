//
// Lex.c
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

#include <Lex.h>

#include <assert.h>
#include <stdio.h>

//===-----------------------------------------------------------------------===
//
// * Lexing
//
//===-----------------------------------------------------------------------===

// * isDigit
//
bool isDigit(char ch)
{
    return ( '0' <= ch && ch <= '9' );
}

// * findDigitsEnd
//
char const* findDigitsEnd(char const* p, char const* const end)
{
    assert( p <= end );

    while ( p < end && isDigit(*p) )
    {
        ++p;
    }

    return p;
}

// * findSpaceEnd
//
char const* findSpaceEnd(char const* p, char const* const end)
{
    assert( p <= end );

    while ( p < end && ' ' == *p )
    {
        ++p;
    }

    return p;
}

//===-----------------------------------------------------------------------===
// * lex
//===-----------------------------------------------------------------------===

static void lexError_
(
    char const* msg,
    char const* line,
    char const* pos
)
{
    printf("! ");

    for (char const* p = line; p < pos; ++p)
    {
        putchar(' ');
    }

    printf("^--- %s\n\n", msg);
}

bool lex(TokenStream** pTokStrm, char const* begin, char const* const end)
{
    char const* line = begin;
    char const* p    = begin;

    while ( p < end )
    {
        if ( isDigit(*p) )
        {
            auto tokEnd = findDigitsEnd(p+1, end);

            if ( !tokStrmLiteral(pTokStrm, TOK_INT, p, tokEnd) )
            {
                lexError_("Token too long", line, p);
                return false;
            }

            p = tokEnd;
        }
        else
        {
            switch ( *p )
            {
                case ' ':
                {
                    auto tokEnd = findSpaceEnd(p+1, end);

                    if ( !tokStrmSpace(pTokStrm, TOK_SPACE, p, tokEnd) )
                    {
                        lexError_("Space too long", line, p);
                        return false;
                    }

                    p = tokEnd;
                    break;
                }

                case '+':
                case '-':
                case '*':
                case '/':

                case '(':
                case ')':

                    if ( !tokStrmToken(pTokStrm, *p) )
                    {
                        lexError_("Unable to insert token", line, p);
                        return false;
                    }

                    ++p;

                    break;

                default:

                    lexError_("Unrecognized text", line, p);
                    return false;
            }
        }
    }

    return true;
}

