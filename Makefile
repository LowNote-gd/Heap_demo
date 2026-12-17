CC = gcc
CFLAGS = -std=c2x -Wall -Wextra -pedantic-errors -Iinclude

TARGET = heap_demo
OBJECT = alloc.o
SOURCE = src/alloc.c
HEADER = include/alloc.h

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECT)
	$(CC) $(CFLAGS) $(OBJECT) -o $(TARGET)

$(OBJECT): $(SOURCE) $(HEADER)
	$(CC) $(CFLAGS) -c $(SOURCE) -o $(OBJECT)

clean:
	rm -f $(OBJECT) $(TARGET)