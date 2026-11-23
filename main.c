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
#include <Lex.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <stdint.h>
#include <string.h>

//===-----------------------------------------------------------------------===
// * BinaryOperator
//===-----------------------------------------------------------------------===

typedef enum BinaryOperator : uint8
{
    BINOP_INVALID   = 0,
}
BinaryOperator;

//===-----------------------------------------------------------------------===
// * ReorderOp
//===-----------------------------------------------------------------------===

typedef struct ReorderOp
{
    BinaryOperator  type;
    uint8           precedence;
}
ReorderOp;

//===-----------------------------------------------------------------------===
//
// * Cadence
//
//===-----------------------------------------------------------------------===

typedef struct Cadence
{
    ReorderOp   reorderOps[UINT8_MAX];
    uint8       reorderTop;

    int         vals[UINT8_MAX];
    uint8       valTop;
}
Cadence;

// * Value stack
//
bool pushVal(Cadence* c, int val)
{
    if ( UINT8_MAX - 1 <= c->valTop ) 
    {
        puts("! Too many values\n");
        return false;
    }

    c->vals[c->valTop] = val;
    ++c->valTop;

    return true;
}

// * printVals
//
void printVals(Cadence const* c)
{
    if ( 0 == c->valTop ) {
        return;
    }

    printf("%d", c->vals[0]);

    for (uint8 iv = 1; iv < c->valTop; ++iv)
    {
        printf(", %d", c->vals[iv]);
    }
}

// * Reorder operation stack
//
bool reorderEmpty(Cadence const* c)
{
    return 0 == c->reorderTop;
}

bool pushReorderOp(Cadence* c, ReorderOp const* op)
{
    if ( UINT8_MAX - 1 <= c->reorderTop )
    {
        puts("! Too many reorder operations\n");
        return false;
    }

    c->reorderOps[c->reorderTop] = *op;
    ++c->reorderTop;

    return true;
}

void reorderTop(Cadence const* c, ReorderOp* op)
{
    assert( !reorderEmpty(c) );

    *op = c->reorderOps[c->reorderTop-1];
}

// * binOp
//
void binOp(Cadence* c)
{
    assert( !reorderEmpty(c) && 2 <= c->valTop );

    int  const rhs = c->vals[c->valTop-1];
    int  const lhs = c->vals[c->valTop-2];
    auto const op  = c->reorderOps[c->reorderTop-1];

    printf("   %c      : ", (char)op.type);
    printVals(c);

    int result = 0;

    switch ( (uint8)op.type )
    {
        case '+':
            result = lhs + rhs;
            break;

        case '-':
            result = lhs - rhs;
            break;

        case '*':
            result = lhs * rhs;
            break;

        case '/':
            result = lhs / rhs;
            break;

        default:

            assert( false );
            exit(EXIT_FAILURE);
    }

    c->reorderTop -= 1;
    c->valTop     -= 1;

    c->vals[c->valTop-1] = result;

    printf(" : ");
    printVals(c);
    printf("\n");
}

//===-----------------------------------------------------------------------===
//
// * Parsing
//
//===-----------------------------------------------------------------------===

static void printSpace_(uint width)
{
    for ( uint ii = 0; ii < width; ++ii )
    {
        putchar(' ');
    }
}

void parseError_(char const* msg, uint pos)
{
    printf("! ");

    printSpace_(pos);

    printf("^--- %s\n\n", msg);
}

bool parseBinaryOperator(ReorderOp* op, TokenIterator* tkit)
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

// * parseNegativeInteger
//
bool parseNegativeInteger(PascalString const* pstr, uint col, int* pValue)
{
    assert( 0 < pstr->len && isDigit(pstr->text[0]) );

    int val = -(pstr->text[0] - '0');

    for ( char const* p = pstr->text + 1, * end = pstr->text + pstr->len ;
            p < end; ++p )
    {
        assert( isDigit(*p) );

        int const digit = *p - '0';

        // INT32_MIN <= (val * 10) - digit
        //
        if ( val < (INT32_MIN + digit) / 10 )
        {
            parseError_("Negative integer overflow", col);
            return false;
        }

        val = (val * 10) - digit;
    }

    *pValue = val;

    return true;
}

// * parseInteger
//
bool parseInteger(PascalString const* pstr, uint col, int* pValue)
{
    assert( 0 < pstr->len);

    int val = 0;

    for ( char const* p = pstr->text, * end = pstr->text + pstr->len ;
            p < end; ++p )
    {
        assert( isDigit(*p) );

        int const digit = *p - '0';

        // (val * 10) + digit <= INT_MAX
        //
        if ( (INT32_MAX - digit) / 10 < val )
        {
            parseError_("Integer overflow", col);
            return false;
        }

        val = (val * 10) + digit;
    }

    *pValue = val;

    return true;
}

// * findClosingParenthesis
//
bool findClosingParenthesis(TokenIterator* tkit)
{
    assert( '(' == tkit->type );

    uint openingColumn = tkit->col;
    int  depth         = 0;

    for ( ;; )
    {
        if ( '(' == tkit->type )
        {
            ++depth;
        }
        else if ( ')' == tkit->type )
        {
            --depth;

            if ( 0 == depth )
            {
                break;
            }
        }

        if ( !tkNext(tkit) )
        {
            parseError_("Unmatched '('", openingColumn);
            return false;
        }
    }

    return true;
}

// * parse
//
bool parse(Cadence* c, TokenIterator* it);

// * parsePrimary
//
bool parsePrimary(Cadence* c, TokenIterator* tkit)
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

    if ( TOK_INT == tkit->type )
    {
        int value = 0;

        if ( negate )
        {
            if ( !parseNegativeInteger(tkStr(tkit), tkit->col, &value) )
            {
                return false;
            }

            printf("  -%.*s\n", tkit->width, tkit->p + 2);

            negate = false;
        }
        else
        {
            if ( !parseInteger(tkStr(tkit), tkit->col, &value) )
            {
                return false;
            }

            printf("  %.*s\n", tkit->width, tkit->p + 2);
        }

        if ( !pushVal(c, value) )
        {
            return false;
        }
    }
    else if ( '(' == tkit->type )
    {
        auto endIt = *tkit;

        if ( !findClosingParenthesis(&endIt) )
        {
            return false;
        }

        tkit->end = endIt.p;

        if ( !tkNext(tkit) )
        {
            // the successful return of findClosingParenthesis()
            // means this cannot fail, but logic errors exist
            assert( false );
        }

        if ( !parse(c, tkit) )
        {
            return false;
        }

        *tkit = endIt;
    }
    else
    {
        parseError_("Expected primary expression", tkit->col);
        return false;
    }

    if ( negate )
    {
        printf("   NEGATE : ");
        printVals(c);

        c->vals[c->valTop-1] = -c->vals[c->valTop-1];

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

// * parse
//
bool parse(Cadence* c, TokenIterator* it)
{
    auto reorderBase = c->reorderTop;

    if ( !parsePrimary(c, it) )
    {
        return false;
    }

    while ( !tkIsEnd(it) )
    {
        ReorderOp currOp = { BINOP_INVALID, 0 };

        if ( !parseBinaryOperator(&currOp, it) )
        {
            return false;
        }

        while ( reorderBase < c->reorderTop )
        {
            ReorderOp top;

            reorderTop(c, &top);

            if ( top.precedence < currOp.precedence )
            {
                break;
            }

            binOp(c);
        }

        if ( !pushReorderOp(c, &currOp) )
        {
            return false;
        }

        if ( !parsePrimary(c, it) )
        {
            return false;
        }
    }

    while ( reorderBase < c->reorderTop )
    {
        binOp(c);
    }

    return true;
}

//===-----------------------------------------------------------------------===
// * main
//===-----------------------------------------------------------------------===

int main( [[maybe_unused]]  int const  argc,
          [[maybe_unused]] char const* argv[argc+1] )
{
    auto tokStrm = allocTokenStream();

    if ( nullptr == tokStrm ) {
        return EXIT_FAILURE;
    }

    Cadence c = {};

    size_t lineCapacity = 0;
    char*  line         = nullptr;
    int    result       = EXIT_SUCCESS;

    for ( ;; )
    {
        c.reorderTop = 0;
        c.valTop     = 0;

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
            TokenIterator it = {};

            if ( !tokStrmIterate(tokStrm, &it) )
            {
                puts("! Invalid token stream\n");
                exit(EXIT_FAILURE);
            }

            parse(&c, &it);

            // printTokens(tokStrm);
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

