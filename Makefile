CC     = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -O2

simple-shell: simple-shell.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f simple-shell

.PHONY: clean
