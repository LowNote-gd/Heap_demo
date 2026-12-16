CC = gcc
CFLAGS = -std=c2x -Wall -Wextra -pedantic-errors

TARGET = heap_demo
SOURCE = alloc.c
OBJECT = alloc.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECT)
	$(CC) $(CFLAGS) $(OBJECT) -o $(TARGET)

$(OBJECT): $(SOURCE) alloc.h
	$(CC) $(CFLAGS) -c $(SOURCE) -o $(OBJECT)

clean:
	rm -f $(OBJECT) $(TARGET)