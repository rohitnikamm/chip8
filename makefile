
CFLAGS=-std=c17 -Wall -Wextra -Werror # use C17 and enable warnings and extras

all:
	gcc chip8.c -o chip8 $(CFLAGS) `sdl2-config --cflags --libs`
