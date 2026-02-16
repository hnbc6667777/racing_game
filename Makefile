CC = gcc
CFLAGS = -Wall -O2
LDFLAGS = -lglfw -lGL -lm

OBJS = main.o vec3.o shader.o mesh.o game.o render.o

racing_game: $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c common.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f racing_game $(OBJS)

.PHONY: clean
