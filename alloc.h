/* alloc.h */
#pragma once
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <errno.h>


#define packed __attribute__((__packed__))
#define unused __attribute__((__unused__))
#define Maxwords ((1024*1024*1024/8) - 1)

#define ErrNoMem    1
#define ErrUnknown  2

typedef uint8_t int8;
typedef uint16_t int16;
typedef uint32_t int32;
typedef uint64_t int64;
//typedef unsigned _BitInt(128) int128;
typedef void heap;
typedef size_t word;

struct packed s_header {
    word w: 30;
    bool allocated: 1;
    bool unused reserved: 1;
};
typedef struct packed s_header header;

#define $1 (int8 *)
#define $2 (int16)
#define $4 (int32)
#define $8 (int64)
#define $16 (int128)
#define $c (char *)
#define $i (int)
#define $v (void *)
#define $h (header *)

#define reterr(x) do { \
    errno = (x); \
    return $v 0; \
} while (false)
#define findblock(x) findblock_($h memspace, (x), 0)
#define show() show_($h memspace)

void show_(header*);
header *findblock_(header*, word, word);
void *mkalloc(word, header*);
void *alloc(uint32_t);
int main(int, char**);