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

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <stdint.h>
#include <string.h>

//===-----------------------------------------------------------------------===
// * PascalString
//===-----------------------------------------------------------------------===

typedef struct PascalString
{
    uint8   len;
    char    text[];
}
PascalString;

static_assert( 1 == sizeof(PascalString) );

// * printPStr
//
void printPStr(PascalString const* pstr)
{
    printf("%.*s", (int)pstr->len, pstr->text);
}

//===-----------------------------------------------------------------------===
// * Token
//===-----------------------------------------------------------------------===

typedef enum Token : uint8
{
    // * Two byte tokens
    //
    SPACE   = 1,    // + # of spaces

    // * Multi-byte tokens
    //
    INT     = 2,    // + len + [text]

    // * Single byte tokens
    //
    EOT     = 0xff
}
Token;

// * isWhiteSpace
//
bool isWhiteSpace(Token type)
{
    return type <= SPACE;
}

//===-----------------------------------------------------------------------===
// * Operator
//===-----------------------------------------------------------------------===

typedef enum Operator : uint8
{
    EOE     = 1,    // end of expression (precedence = 1)
    NEGATE  = 4,    // unary             (precedence = 4)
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
    uint8       tokens[3*UINT8_MAX];

    Operation   ops[UINT8_MAX];
    uint8       optop;

    int         vals[UINT8_MAX];
    uint8       valtop;
}
Cadence;

uint8 const* cdtkBegin(Cadence const c[static 1])
{
    return c->tokens;
}

uint8 const* cdtkEnd(Cadence const c[static 1])
{
    return c->tokens + sizeof(c->tokens);
}

uint8* cdtkBeginM(Cadence c[static 1])
{
    return c->tokens;
}

uint8* cdtkEndM(Cadence c[static 1])
{
    return c->tokens + sizeof(c->tokens);
}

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

bool lex(Cadence *c, uint8 lineLength, char const line[static lineLength])
{
    uint8*       tk    = cdtkBeginM(c);
    uint8 const* tkend = cdtkEndM(c);

    char const* p   = line;
    char const* end = line + lineLength;

    while ( p < end )
    {
        if ( isDigit(*p) )
        {
            if ( tkend < tk + 3 )
            {
                lexError_("Token buffer overflow", line, p);
                return false;
            }

            int    val   = (int)*p - '0';
            uint8* tklen = tk + 1;

            *tk++ = INT;
            *tk++ = 1;
            *tk++ = *p;

            while ( ++p < end && isDigit(*p) )
            {
                if ( tk == tkend )
                {
                    lexError_("Token buffer overflow", line, p);
                    return false;
                }

                if ( INT_MAX / 10 - 9 < val )
                {
                    lexError_("Integer overflow", line, p);
                    return false;
                }

                val = (val * 10) + (*p - '0');

                *tk++ = *p;
                ++*tklen;
            }
        }
        else
        {
            switch ( *p )
            {
                case ' ':

                    if ( tkend < tk + 2 )
                    {
                        lexError_("Token buffer overflow", line, p);
                        return false;
                    }

                    uint8* nspc = tk + 1;

                    *tk++ = SPACE;
                    *tk++ = 1;

                    while ( ++p < end && ' ' == *p )
                    {
                        ++*nspc;
                    }

                    break;

                case '+':
                case '-':
                case '*':
                case '/':

                    if ( tk == tkend )
                    {
                        lexError_("Token buffer overflow", line, p);
                        return false;
                    }

                    *tk++ = *p++;

                    break;

                default:

                    lexError_("Unrecognized text", line, p);
                    return false;
            }
        }
    }

    if ( tk == tkend )
    {
        lexError_("Token buffer overflow", line, p);
        return false;
    }

    *tk++ = EOT;

    return true;
}

//===-----------------------------------------------------------------------===
// * TokenIterator
//===-----------------------------------------------------------------------===

typedef struct TokenIterator
{
    uint8 const*    tk;
    uint8 const*    end;
    uint8           col;
    uint8           width;
    uint8           len;
    bool            valid;
}
TokenIterator;

// * tkIsEnd
//
bool tkIsEnd(TokenIterator const it[static 1])
{
    return ( it->end <= it->tk || EOT == it->tk[0] );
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
    it->tk    = tk;
    it->end   = end;
    it->col   = col;
    it->width = 0;
    it->len   = 0;
    it->valid = false;

    if ( end <= tk ) {
        return false;
    }

    auto const type = tk[0];

    if ( type <= SPACE )
    {
        if ( end < tk + 2 ) {
            puts("! Invalid SPACE encoding\n");
            return false;
        }

        it->width = tk[1];
        it->len   = 2;
        it->valid = true;
    }
    else if ( type <= INT )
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
        switch ( it->tk[0] )
        {
            case '+':
            case '-':
            case '*':
            case '/':
            case EOT:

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

    return tkInit( it, it->tk + it->len, it->end,
                   it->col + it->width );
}

// * tkNext
//
bool tkNext(TokenIterator it[static 1])
{
    if ( !tkNextInner(it) ) {
        return false;
    }

    if ( !isWhiteSpace(it->tk[0]) ) {
        return true;
    }

    if ( !tkNextInner(it) ) {
        return false;
    }

    assert( !isWhiteSpace(it->tk[0]) );

    return !isWhiteSpace(it->tk[0]);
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

bool cdtkInit(TokenIterator* it, Cadence const c[static 1])
{
    return tkInit( it, cdtkBegin(c), cdtkEnd(c), 0 );
}

Token tkType(TokenIterator const it[static 1])
{
    return it->tk[0];
}

PascalString const* tkStr(TokenIterator const it[static 1])
{
    assert( it->valid && INT == tkType(it) );

    return (PascalString const*)(it->tk + 1);
}

bool printTokens(Cadence const* c)
{
    TokenIterator it;

    if ( !cdtkInit(&it, c) )
    {
        puts("! Invalid token stream\n");
        return false;
    }

    printSpace(2);

    while ( !tkIsEnd(&it) )
    {
        switch ( it.tk[0] )
        {
            case SPACE:

                printSpace(it.width);
                break;

            case INT:

                printPStr( tkStr(&it) );
                break;

            default:

                putchar( tkType(&it) );
                break;
        }

        if ( !tkNextInner(&it) )
        {
            puts("! Invalid token encoding\n");
            return false;
        }
    }

    if ( it.tk == it.end )
    {
        puts("! End of token stream not found\n");
        return false;
    }

    assert( EOT == tkType(&it) );

    printf("\n");

    return true;
}

void parseError_(char const msg[static 1], uint8 pos)
{
    printf("! ");

    printSpace(pos);

    printf("^--- %s\n\n", msg);
}

bool parseOperator(Operation op[static 1], TokenIterator tkit[static 1])
{
    assert( tkit->valid && 1 == tkit->len );

    auto const type = (uint8)tkType(tkit);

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
    assert( tkit->valid );

    bool negate = false;

    if ( '-' == tkType(tkit) )
    {
        negate = true;

        if ( !tkNext(tkit) )
        {
            parseError_("Unexpected end of expression", tkit->col);
            return false;
        }
    }

    if ( INT != tkType(tkit) )
    {
        parseError_("Expected primary expression", tkit->col);
        return false;
    }

    printf("  %.*s\n", (int)tkit->width, tkit->tk + 2);

    int val = 0;

    for ( char const* p = (char const*)(tkit->tk + 2), * end = p + tkit->width ;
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
bool parse(Cadence c[static 1])
{
    c->optop  = 0;
    c->valtop = 0;

    TokenIterator it;

    if ( !cdtkInit(&it, c) )
    {
        puts("! Invalid token stream\n");
        return false;
    }

    if ( !pushOp(c, (Operation){ EOE, 1 }) )
    {
        return false;
    }

    if ( !parsePrimary(c, &it) )
    {
        return false;
    }

    while ( !tkIsEnd(&it) )
    {
        Operation op;

        if ( !parseOperator(&op, &it) )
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

        if ( !parsePrimary(c, &it) )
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
    Cadence* c = calloc( 1, sizeof(Cadence) );

    if ( nullptr == c ) {
        return EXIT_FAILURE;
    }

    size_t lineCapacity = 0;
    char*  line         = nullptr;
    int    result       = EXIT_SUCCESS;

    for ( ;; )
    {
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

        if ( UINT8_MAX < len )
        {
            puts("! Line too long\n");
            continue;
        }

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
        if ( lex(c, (uint8)len, line) )
        {
            parse(c);
            //printTokens(c);
        }
    }

    // * Cleanup
    //
    lineCapacity = 0;

    free(line);
    line = nullptr;

    free(c);
    c = nullptr;

    return result;
}

