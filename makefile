
target = cadence

cflags = -std=c23 -funsigned-char -I. -Wall -Wextra
lflags =
objects = main.o PascalString.o Token.o Lex.o IR.o

$(target): $(objects)
	cc -o $(target) $(lflags) $(objects)

%.o: %.c Common.h
	cc -c -o $@ $(cflags) $<

PascalString.o: PascalString.h
Token.o: Token.h PascalString.h
Lex.o: Lex.h Token.h PascalString.h
IR.o: IR.h

main.o: PascalString.h Token.h Lex.h IR.h

.PHONY: run
run: $(target)
	./$(target)

.PHONY: clean
clean:
	rm -f $(target) *.o *.core

