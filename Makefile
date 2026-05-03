MAKEFLAGS += -s

CC = gcc
CFLAGS = -std=c2x
LDFLAGS = -lncursesw

run:
	$(MAKE) gol
	./gol

gol: gol.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	$(RM) gol
