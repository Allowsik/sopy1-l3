CC = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -g -pthread
PROGRAMS = kasy bank polki matrix signals workers tour
all: $(PROGRAMS)
$(PROGRAMS): %: %.c lab.h
	$(CC) $(CFLAGS) $< -o $@
tour: tracks.h
