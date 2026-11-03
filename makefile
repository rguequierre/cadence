
target = cadence

cflags = -std=c23 -funsigned-char -I. -Wall -Wextra
lflags =
objects = main.o

$(target): $(objects)
	cc -o $(target) $(lflags) $(objects)

%.o: %.c Common.h
	cc -c -o $@ $(cflags) $<

.PHONY: run
run: $(target)
	./$(target)

.PHONY: clean
clean:
	rm -f $(target) *.o

