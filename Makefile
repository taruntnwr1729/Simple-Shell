CC     = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -O2

# Build all binaries by default
all: simple-shell fib helloworld

simple-shell: simple-shell.c
	$(CC) $(CFLAGS) -o $@ $<

fib: fib.c
	$(CC) $(CFLAGS) -o $@ $<

helloworld: helloworld.c
	$(CC) $(CFLAGS) -o $@ $<


clean:
	rm -f simple-shell fib helloworld

.PHONY: all clean