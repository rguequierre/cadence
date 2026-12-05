## Cadence

Little more than the very beginnings of an idea for a code interpreter, which I hope will assist me in eventually creating the kind of code-based visual art that I cannot yet even envision but expect one day to create

### Foundational Theory

Empirical science teaches us that mathematical and logical theories must be grounded in and representative of observable, measurable, concrete reality. Adapting that lesson, for my own ability to trust what I'm trying to do when I am not even remotely an expert in this field, I feel safest if I ground my design decisions upon the observable, measurable, concrete reality of the machine itself, or at least *a* machine. That is something I can trust, especially when I can't trust my own logic to resolve ambiguous or undecidable design questions. I have chosen the 32 bit RISC V ISA as a starting point to represent reality, largely for esthetic and feeling reasons, because although unsuccessful, I am an artist, not a technnologist. All modern machines are nearly identical anyhow, so clarity of ISA and straight up personal preference are just as valid a basis for choice as anything else. Furthermore, not only is the RV32I base instruction set along with the M extension something that I can mentally grasp from the very beginning, the broader design of RISC V is quite simply brilliant and so carefully thought out, it would be a pleasure for me to try to show respect for the work of its designers

## v0.002

The full extent of defined lexicographical and syntactical types and operators for this version are:

* Signed decimal integer literals
* Binary operators: +, -, *, /
* Prefix operator: -
* Subexpression grouping: ()

### Integers

Integers shall be defined as 32 bits and shall be understood to correspond directly to a machine register as defined by the RV32I base instruction set. 64-bit architectures are TDB and shall only if ever be reached inductively

All questions of arithmetic behavior shall be resolved by reference to the explicitly defined behavior of the RV32I base instruction set and M extension. Of note, signed integer overflow shall be defined behavior, as shall divide by zero

### Theory of Operation

Only binary (infix) operators have meaningful precedence. Everything else can be parsed predictively. Furthermore, binary operator precedence need not imply an AST or any tree-like structure at all, but only a linear syntax stream with operator reordering, conceptually somewhat like I- or P-frames, along with a value stack where each binary operator collapses the top two values to a resulting value. Prefix operators such as negation, the only one defined here thus far, can be parsed predictively, and affect only the value at the top of the stack

Subexpressions grouped in parentheses are treated somewhat conceptually like subordinate clauses in human language: nested, but not properly hierarchical. All expressions place or leave a single 32 bit integer value on the top of the value stack, and parenthetically grouped subexpressions are no different

There are effectively only two categories: primary expressions and binary operators. In pseudocode, omitting error checking for the sake of brevity, the top level parse function which encodes a linear syntax stream with reorderable binary operations is:

```
parsePrimary(&tokIter)

while ( !isEnd(tokIter) )
{
    currOp := parseBinaryOperator(&tokIter)

    while ( !isEmpty(reorderOps) &&
            top(reorderOps).precedence >= currOp.precedence )
    {
        encodeBinOp( top(reorderOps) )
        pop(reorderOps)
    }

    push(reorderOps, currOp)

    parsePrimary(&tokIter)
}

while ( !isEmpty(reorderOps) )
{
    encodeBinOp( top(reorderOps) )
    pop(reorderOps)
}
```

### Primary Syntax Elements

In the absence of a prefix operator, signed decimal integer tokens are converted directly to one byte of opcode "li" followed by four bytes of value in big-endian byte order, because it's easier to shift bytes in from the right, and one should never load unaligned multi-byte values, even if the processor architecture supports it. More compact encodings would be possible

Negation of a parenthetically grouped subexpression is encoded by a single byte trailing opcode "negate". Such behavior is expected to apply as well to "lw", "lh", and "lb" opcodes once variables are implemented

A negation prefix operator token followed directly by a decimal integer literal shall be parsed together predictively in order to simplify range checking, which will be more important once unsigned integers are introduced

Upon encountering `'('`, the closing `')'` shall be found, and the outermost parse function shall be called again with a new token iterator whose range is bounded by those parentheses, conceptually a bit like collapsing a subordinate clause in German once the verb at the end has been reached. Subexpression parsing operates on the exact same value stack, leaving a single integer at the top just as if it were "li"

### Integer Sizes

Currently only 32 bit signed integer is defined, and it corresponds directly to a word in RISC V nomenclature

short and ushort will be defined as exactly 16 bits when introduced and will correspond directly to a RISC V half word

There will be no explicit signed char and no unsigned char, but only int8 and uint8, which of course correspond to a RISC V byte

The char type itself will be distinct from int8 and uint8, and will always be defined as an 8 bit unsigned value, because it is conceptually an index into a table of character values, not a character value itself

I have no intention of ever supporting Unicode. Text handling beyond diagnostic messages is just as complicated as graphics processing and deserves to be separated into dedicated libraries built by domain experts, for example ICU. Programming language designers are out of our depth in handling either of those domains in the language itself

### Token Stream

To be further described. Briefly, the appropriate "fundamental unit of inspection" of software source code is the token, not the individual textual character. Code is not text, but instead a stream of variable length atomic tokens. Forward traversal should not care about contents which are only needed by parsing, and should be able to rely on no more than category and length. I want to be able to iterate through tokens potentially many times, and to do so without re-identifying each token every time

### IR/Bytecode

To be further described. Operating on a value stack, it is in a way "headless", and thus the anithesis of SSA, because temporary values are unnamed. Eventually it will have instructions to update symbol tables and a data stack which will be separate from the value stack

## Undefined Behavior

There shall be no explicitly undefined behavior. That is a firm principle. Ambiguity is corrosive to understanding, and opportunities for compiler optimizations are not an acceptable excuse. It is no longer 1976. Any actual undefined or ambiguous behavior is a mistake or oversight on my part. Such mistakes and oversights will occur, and it is my responsibility to recitfy them. Incomplete, that is to say not yet defined behavior, is a natural consequence of building inductively and only means that I haven't gotten that far yet. Correctness expectations shall only apply to what has thus far been explicitly defined, and that expectation shall hold with each and every increase in features

## Compiling

I have only tested this on FreeBSD 15 with clang version 19 and gmake. IIRC, Debian 13 with gcc only supports `getline()` with -std=gnu23 or some define like GNU_SOURCE. This won't build directly in such a case. I cannot speak to other Linux distros, nor the Mac, and most certainly not to Windows. Also, modern systems have almost entirely converged upon either ILP32 or LP64, and I am explicitly being non-portable beyond that. I have no interest in trying to envision and accommodate behavior that I cannot test, and this is only for my own purposes anyhow

## Finally

I just want to be able to touch the machine, and to do so safely and fluently. It is my own responsibility to do something about it if that's what I want. Physical reality is the only reality I can trust. If that physical reality, in the form of a microprocessor, has been created by other human beings, so much the better
