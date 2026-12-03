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
#include <IR.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <stdint.h>
#include <string.h>

//===-----------------------------------------------------------------------===
// * ReorderOp
//===-----------------------------------------------------------------------===

typedef struct ReorderOp
{
    Operator    type;
    uint8       precedence;
}
ReorderOp;

//===-----------------------------------------------------------------------===
//
// * Cadence
//
//===-----------------------------------------------------------------------===

typedef struct Cadence
{
    ReorderOp       reorderOps[UINT8_MAX];
    uint8           reorderTop;

    int             vals[UINT8_MAX];
    uint8           valTop;

    TokenStream*    tokStrm;
    IRStream*       irStrm;
}
Cadence;

// * deallocCadence
//
[[nodiscard]] Cadence* deallocCadence(Cadence* c)
{
    c->tokStrm = deallocTokenStream(c->tokStrm);
    c->irStrm  = deallocIRStream(c->irStrm);

    free(c);

    return nullptr;
}

// * allocCadence
//
[[nodiscard]] Cadence* allocCadence(void)
{
    Cadence* c = calloc( 1, sizeof(Cadence) );

    if ( nullptr == c )
    {
        return nullptr;
    }

    c->tokStrm = allocTokenStream();

    if ( nullptr == c->tokStrm )
    {
        goto error1;
    }

    c->irStrm = allocIRStream();

    if ( nullptr == c->irStrm )
    {
        goto error2;
    }

    return c;

    // * Cleanup on error
    //
error2:

    c->tokStrm = deallocTokenStream(c->tokStrm);

error1:

    free(c);

    return nullptr;
}

// * cdncReset
//
void cdncReset(Cadence* c)
{
    tokStrmReset(c->tokStrm);
    irStrmReset(c->irStrm);

    c->reorderTop = 0;
    c->valTop     = 0;
}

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

    printf(" %d", c->vals[0]);

    for (uint8 iv = 1; iv < c->valTop; ++iv)
    {
        printf(", %d", c->vals[iv]);
    }

    printf("\n");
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
void binOp(Cadence* c, Operator op)
{
    assert( 2 <= c->valTop );

    int const rhs = c->vals[c->valTop-1];
    int const lhs = c->vals[c->valTop-2];

    int result = 0;

    switch ( op )
    {
        case OP_ADD:
            result = lhs + rhs;
            break;

        case OP_SUB:
            result = lhs - rhs;
            break;

        case OP_MUL:
            result = lhs * rhs;
            break;

        case OP_DIV:
            result = lhs / rhs;
            break;

        default:

            puts("! Invalid binary operator\n");
            assert( false );
            exit(EXIT_FAILURE);
    }

    c->valTop -= 1;

    c->vals[c->valTop-1] = result;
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
            op->type       = OP_ADD;
            op->precedence = 2;
            break;

        case '-':
            op->type       = OP_SUB;
            op->precedence = 2;
            break;

        case '*':
            op->type       = OP_MUL;
            op->precedence = 3;
            break;

        case '/':
            op->type       = OP_DIV;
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

            negate = false;
        }
        else
        {
            if ( !parseInteger(tkStr(tkit), tkit->col, &value) )
            {
                return false;
            }
        }

        if ( !irStrmImmediate(&c->irStrm, value) )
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
        if ( !irStrmOp(&c->irStrm, OP_NEGATE) )
        {
            return false;
        }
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
        ReorderOp currOp = { OP_INVALID, 0 };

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

            if ( !irStrmOp(&c->irStrm, top.type) )
            {
                return false;
            }

            --c->reorderTop;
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
        ReorderOp top;
        reorderTop(c, &top);

        if ( !irStrmOp(&c->irStrm, top.type) )
        {
            return false;
        }

        --c->reorderTop;
    }

    return true;
}

//===-----------------------------------------------------------------------===
// * interpret
//===-----------------------------------------------------------------------===

bool interpret(Cadence* c)
{
    OpIterator it;

    if ( !irStrmIterate(c->irStrm, &it) )
    {
        return false;
    }

    while ( !opIsEnd(&it) )
    {
        switch ( it.type )
        {
            case OP_NEGATE:

                c->vals[c->valTop-1] = -c->vals[c->valTop-1];
                printf("  negate         :");
                break;

            case OP_ADD:

                binOp(c, it.type);
                printf("  add            :");
                break;

            case OP_SUB:

                binOp(c, it.type);
                printf("  sub            :");
                break;

            case OP_MUL:

                binOp(c, it.type);
                printf("  mul            :");
                break;

            case OP_DIV:

                binOp(c, it.type);
                printf("  div            :");
                break;

            case OP_LI:
            {
                int32 val = opVal(&it);

                if ( !pushVal(c, val) )
                {
                    return false;
                }

                printf("  li %-11d :", val);
                break;
            }

            default:

                puts("! Invalid operation\n");
                assert( false );
                exit(EXIT_FAILURE);
        }

        printVals(c);

        if ( !opNext(&it) )
        {
            return false;
        }
    }

    assert( 1 == c->valTop );

    printf("\n  %d\n\n", c->vals[0]);

    return true;
}

//===-----------------------------------------------------------------------===
// * main
//===-----------------------------------------------------------------------===

int main( [[maybe_unused]]  int const  argc,
          [[maybe_unused]] char const* argv[argc+1] )
{
    auto c = allocCadence();

    if ( nullptr == c )
    {
        return EXIT_FAILURE;
    }

    size_t lineCapacity = 0;
    char*  line         = nullptr;
    int    result       = EXIT_SUCCESS;

    for ( ;; )
    {
        cdncReset(c);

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
        if ( lex(&c->tokStrm, line, line+len) )
        {
            TokenIterator it = {};

            if ( !tokStrmIterate(c->tokStrm, &it) )
            {
                puts("! Invalid token stream\n");
                exit(EXIT_FAILURE);
            }

            if ( parse(c, &it) )
            {
                interpret(c);
            }
        }
    }

    // * Cleanup
    //
    lineCapacity = 0;

    free(line);
    line = nullptr;

    c = deallocCadence(c);

    return result;
}

