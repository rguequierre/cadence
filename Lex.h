//
// Lex.h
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
#include <Token.h>

//===-----------------------------------------------------------------------===
//
// * Lexing
//
//===-----------------------------------------------------------------------===

// * isDigit
//
bool isDigit(char ch);

// * findDigitsEnd
//
char const* findDigitsEnd(char const* p, char const* const end);

// * findSpaceEnd
//
char const* findSpaceEnd(char const* p, char const* const end);

//===-----------------------------------------------------------------------===
// * lex
//===-----------------------------------------------------------------------===

bool lex(TokenStream** pTokStrm, char const* begin, char const* const end);

