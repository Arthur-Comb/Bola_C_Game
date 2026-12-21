# Compilation de Bola sous Linux / macOS (et Windows avec MinGW + make)
CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

bola: Bola.c
	$(CC) $(CFLAGS) -o $@ Bola.c

clean:
	rm -f bola

.PHONY: clean
