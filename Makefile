# Suggested Makefile snippet (drop-in replacement if you want)
CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -fPIC -I./include
LDFLAGS ?= 

INCLUDE_DIR = ./include
SRC_FILES   = $(wildcard src/*.c)

all: isos_loader library.so

library.so: library.c
	$(CC) -shared -I $(INCLUDE_DIR) -fvisibility=hidden -o $@ $^ -Wl,-soname,library.so

isos_loader: $(SRC_FILES:.c=.o)
	$(CC) -o $@ $(SRC_FILES) $(CFLAGS) $(LDFLAGS)

src/%.o: src/%.c
	$(CC) -c -o $@ $< $(CFLAGS)

clean:
	@rm -f *.o src/*.o *.so isos_loader tools/a.out library.so.enc

.PHONY: all clean
