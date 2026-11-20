//
// main.c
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
#include <PascalString.h>
#include <Token.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <stdint.h>
#include <string.h>

//===-----------------------------------------------------------------------===
// * Operator
//===-----------------------------------------------------------------------===

typedef enum Operator : uint8
{
    OP_INVALID  = 0,
    OP_EOE      = 1,    // end of expression (precedence = 1)
    OP_NEGATE   = 4,    // unary             (precedence = 4)
}
Operator;

//===-----------------------------------------------------------------------===
// * Operation
//===-----------------------------------------------------------------------===

typedef struct Operation
{
    Operator    type;
    uint8       precedence;
}
Operation;

//===-----------------------------------------------------------------------===
//
// * Cadence
//
//===-----------------------------------------------------------------------===

typedef struct Cadence
{
    Operation   ops[UINT8_MAX];
    uint8       optop;

    int         vals[UINT8_MAX];
    uint8       valtop;
}
Cadence;

// * Functions
//
bool isDigit(char ch)
{
    return ( '0' <= ch && ch <= '9' );
}

static void lexError_
(
    char const  msg[static 1],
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

// * findDigitsEnd
//
char const* findDigitsEnd(char const* p, char const* const end)
{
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
    while ( p < end && ' ' == *p )
    {
        ++p;
    }

    return p;
}

//===-----------------------------------------------------------------------===
// * lex
//===-----------------------------------------------------------------------===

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

                    tokStrmToken(pTokStrm, *p);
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

//===-----------------------------------------------------------------------===
// * printTokens
//===-----------------------------------------------------------------------===

void printSpace(uint8 width)
{
    for ( uint8 ii = 0; ii < width; ++ii )
    {
        putchar(' ');
    }
}

bool printTokens(TokenStream const* tokStrm)
{
    TokenIterator it = {};

    if ( !tkInit(&it, tokStrmBegin(tokStrm), tokStrmEnd(tokStrm), 0) )
    {
        puts("! Invalid token stream\n");
        return false;
    }

    printSpace(2);

    while ( !tkIsEnd(&it) )
    {
        switch ( it.type )
        {
            case TOK_SPACE:

                printSpace(it.width);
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

//===-----------------------------------------------------------------------===
//
// * Parsing
//
//===-----------------------------------------------------------------------===

void parseError_(char const msg[static 1], uint8 pos)
{
    printf("! ");

    printSpace(pos);

    printf("^--- %s\n\n", msg);
}

bool parseOperator(Operation op[static 1], TokenIterator tkit[static 1])
{
    assert( 1 == tkit->len );

    auto const type = (uint8)tkit->type;

    switch ( type )
    {
        case '+':
        case '-':

            op->type       = type;
            op->precedence = 2;

            break;

        case '*':
        case '/':

            op->type       = type;
            op->precedence = 3;

            break;

        default:

            parseError_("Expected operator", tkit->col);

            op->type       = 0;
            op->precedence = 0;

            return false;
    }

    if ( !tkNext(tkit) )
    {
        parseError_("Unexpected end of expression", tkit->col);
        return false;
    }

    return true;
}

// * Value stack
//
bool pushVal(Cadence c[static 1], int val)
{
    if ( UINT8_MAX - 1 <= c->valtop ) 
    {
        puts("! Too many values\n");
        return false;
    }

    c->vals[c->valtop] = val;
    ++c->valtop;

    return true;
}

// * printVals
//
void printVals(Cadence const c[static 1])
{
    if ( 0 == c->valtop ) {
        return;
    }

    printf("%d", c->vals[0]);

    for (uint8 iv = 1; iv < c->valtop; ++iv)
    {
        printf(", %d", c->vals[iv]);
    }
}

// * parsePrimary
//
bool parsePrimary(Cadence c[static 1], TokenIterator tkit[static 1])
{
    bool negate = false;

    if ( '-' == tkit->type )
    {
        negate = true;

        if ( !tkNext(tkit) )
        {
            parseError_("Unexpected end of expression", tkit->col);
            return false;
        }
    }

    if ( TOK_INT != tkit->type )
    {
        parseError_("Expected primary expression", tkit->col);
        return false;
    }

    printf("  %.*s\n", tkit->width, tkit->p + 2);

    int val = 0;

    for ( char const* p = (char const*)(tkit->p + 2), * end = p + tkit->width ;
            p < end; ++p )
    {
        assert( isDigit(*p) && val <= INT_MAX / 10 - 9 );

        val = (val * 10) + (*p - '0');
    }

    if ( !pushVal(c, val) )
    {
        return false;
    }

    if ( negate )
    {
        printf("   NEGATE : ");
        printVals(c);

        c->vals[c->valtop-1] = -c->vals[c->valtop-1];

        printf(" : ");
        printVals(c);
        printf("\n");
    }

    if ( !tkNext(tkit) )
    {
        parseError_("Unexpected end of expression", tkit->col);
        return false;
    }

    return true;
}

// * Operation stack
//
bool pushOp(Cadence c[static 1], Operation op)
{
    if ( UINT8_MAX - 1 <= c->optop )
    {
        puts("! Too many operations\n");
        return false;
    }

    c->ops[c->optop] = op;
    ++c->optop;

    return true;
}

// * binOp
//
void binOp(Cadence c[static 1])
{
    assert( 2 <= c->optop && 2 <= c->valtop );

    auto const top = c->ops + --c->optop;

    printf("   %c      : ", (char)top->type);
    printVals(c);

    --c->valtop;

    switch ( (uint8)top->type )
    {
        case '+':
            c->vals[c->valtop-1] = c->vals[c->valtop-1] 
                                 + c->vals[c->valtop];
            break;

        case '-':
            c->vals[c->valtop-1] = c->vals[c->valtop-1] 
                                 - c->vals[c->valtop];
            break;

        case '*':
            c->vals[c->valtop-1] = c->vals[c->valtop-1] 
                                 * c->vals[c->valtop];
            break;

        case '/':
            c->vals[c->valtop-1] = c->vals[c->valtop-1] 
                                 / c->vals[c->valtop];
            break;

        default:

            assert( false );
            exit(EXIT_FAILURE);
    }

    printf(" : ");
    printVals(c);
    printf("\n");
}

// * parse
//
bool parse(Cadence c[static 1], TokenIterator it[static 1])
{
    c->optop  = 0;
    c->valtop = 0;

    if ( !pushOp(c, (Operation){ OP_EOE, 1 }) )
    {
        return false;
    }

    if ( !parsePrimary(c, it) )
    {
        return false;
    }

    while ( !tkIsEnd(it) )
    {
        Operation op;

        if ( !parseOperator(&op, it) )
        {
            return false;
        }

        assert( c->ops[0].precedence < op.precedence );

        for ( auto top = c->ops + c->optop - 1 ; 
                top->precedence >= op.precedence ;
                top = c->ops + c->optop - 1 )
        {
            binOp(c);
        }

        if ( !pushOp(c, op) )
        {
            return false;
        }

        if ( !parsePrimary(c, it) )
        {
            return false;
        }
    }

    assert( 1 <= c->optop );

    while ( 1 < c->optop )
    {
        binOp(c);
    }

    printf("  END OF EXPRESSION\n\n");

    return true;
}

//===-----------------------------------------------------------------------===
// * main
//===-----------------------------------------------------------------------===

int main( [[maybe_unused]]  int const  argc,
          [[maybe_unused]] char const* argv[argc+1] )
{
    auto tokStrm = allocTokenStream();

    size_t lineCapacity = 0;
    char*  line         = nullptr;
    int    result       = EXIT_SUCCESS;

    for ( ;; )
    {
        tokStrmReset(tokStrm);

        printf("> ");

        auto len = getline(&line, &lineCapacity, stdin);

        if ( len < 0 )
        {
            if ( feof(stdin) )
            {
                puts("");
            }
            else
            {
                perror("! Failed to read input");
                result = EXIT_FAILURE;
            }

            break;
        }

        if ( 0 == len || '\n' != line[len-1] )
        {
            assert( false );
            puts("! Unexpected system behavior. Exiting");
            break;
        }

        // * Remove newline
        //
        line[--len] = '\0';

        // * Shell commands
        //
        if ( 1 == len )
        {
            if ( 'q' == line[0] ) {
                break;
            }
        }

        // * Lex
        //
        if ( lex(&tokStrm, line, line+len) )
        {
            // parse(c);
            printTokens(tokStrm);
        }
    }

    // * Cleanup
    //
    lineCapacity = 0;

    free(line);
    line = nullptr;

    tokStrm = deallocTokenStream(tokStrm);

    return result;
}

