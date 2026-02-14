/* alloc.h */
#pragma once

#include <stdio.h>
#include <stdbool.h>

#define ALIGNMENT 8
#define HEADER_SIZE 16
#define MIN_BLOCK_SIZE 24

#define ALLOC_BIT 0x1   // 1 bit
#define GET_SIZE(block) ((block)->size_and_flag & ~0x7)             // gets the size of the block not including the last bit
#define IS_ALLOCATED(block) ((block)->size_and_flag & ALLOC_BIT)    //

//Heap Block Structure
struct header {
    size_t size_and_flag;       // 8 bytes
    void* prev;                 // 8 bytes
}typedef Header;        // Header size is 16

static inline void show_header(Header* block)
{
    printf("\n[Block Address: %p]\n", (void*)block);
    printf("[Size: %lu]\n[Allocation: %lu]\n", GET_SIZE(block), IS_ALLOCATED(block));
}
static inline void show_alloc(void* alloc_block)
{
    if (alloc_block != NULL)
    {
        Header* info = (Header*)((char*) alloc_block - HEADER_SIZE);
        printf("\n[Alloc Address: %p]\n", (void*)info);
        printf("[Size: %lu]\n[Allocation: %lu]\n", GET_SIZE(info), IS_ALLOCATED(info));
    } else
    {
        printf("Alloc Failed OUT OF MEMORY\n");
    }
}

//Set the Heap Block Values of size and allocation
static inline void set_header(Header* block, size_t size)
{
    block->size_and_flag = size | ALLOC_BIT;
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

void* alloc(size_t payload);
Header* find_block(size_t required_size);
void heap_init(void* heap, size_t heap_size);
void split_block(Header* block, size_t required_size);
int main(int, char**);