/* alloc.h */
#pragma once

#include <stdio.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <stdbool.h>

#define ALIGNMENT           8
#define HEADER_SIZE         16
#define MIN_HEADER_SIZE     24

#define ALLOC_BIT           0x1
#define GET_SIZE(block)     ((block)->size_and_alloc & ~0x7)
#define IS_ALLOCATED(block) ((block)->size_and_alloc & ALLOC_BIT)

typedef struct header Header;   // 16 bytes
struct header
{
    size_t size_and_alloc;      // 8 bytes
    Header* prev;               // 8 bytes
};

static inline void show_header(Header* h)
{
    printf("\n[Block Address: %p]\n"
                 "[Size: %lu]\n"
                 "[Allocation: %lu]\n"
                 "[Prev Address: %p]\n",
                 (void*)h, GET_SIZE(h), IS_ALLOCATED(h), (void*)h->prev);
}

//Set the Heap Block Values of size and allocation
static inline void set_header(Header* h, size_t size_and_alloc, Header* prev)
{
    h->size_and_alloc = size_and_alloc;
    h->prev = prev;
}

//Aligns Heap Block 8 bytes     block_size = align(payload + header_size)
static inline size_t align(size_t size)
{
    return (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}

//Gives the next Heap Block
static inline Header* next_block(Header* block)
{
    return (Header*)((char*)block + GET_SIZE(block));
}

void show_heap();
void heap_init(size_t size);
void split_block(Header* block, size_t alloc_size);
void coalesce(Header* block);
void free(void* payload_ptr);
void* alloc(size_t payload);
Header* find_block(size_t alloc_size);
int main(int, char**);