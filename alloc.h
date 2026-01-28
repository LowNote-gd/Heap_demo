/* alloc.h */
#pragma once

#include <stdio.h>
#include <stdbool.h>

#define ALIGNMENT 8
#define HEADER_SIZE 8
#define MIN_BLOCK_SIZE 16

//Heap Block Structure
struct header {
    size_t size;
    bool allocated;
}typedef Header;

//Gets size of Heap Block
static inline size_t get_size(Header* h)
{
    return h->size;
}

//Check if Heap Block is allocated
static inline bool is_allocated(Header* h)
{
    return h->allocated;
}

//Set the Heap Block Values of size and allocation
static inline void set_header(Header* h, size_t size, bool allocated)
{
    h->size = size;
    h->allocated = allocated;
}

//Aligns Heap Block 8 bytes     block_size = align(payload + header_size)
static inline size_t align(size_t size)
{
    return (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}

//Gives the next Heap Block
static inline Header* next_block(Header* h)
{
    return (Header*)((char*)h + h->size);
}

void* alloc(size_t payload);
Header* find_block(size_t size_required);
void heap_init(void* heap, size_t heap_size);
void split_block(Header* block, size_t size_required);
int main(int, char**);