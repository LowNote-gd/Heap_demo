/* alloc.c */
#include "alloc.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

/* Metadata chunk before payload ptr. (Must be hidden never return ptr to chunk)
 * Includes size, whether chunk is allocated, and ptr to the chunk before it.
 *
 * Why use bitfields for size and allocated?
 * Instead of adding an int or bool to keep track of allocation, and since the chunk has
 * an 8-byte alignment, it is not using the last 3 bits. All we need is a 0 or 1 to know if allocated.
 * If we used int or bool, struct size would grow from 16 bytes to 24 bytes.
 */
typedef struct header Header;   // 16 bytes
struct header
{
    size_t size      : 63;      // 63 bits for the size
    size_t allocated : 1;       // 1 bit for the flag.
    Header* prev;               // 8 bytes
};
/* Helps compute the header sizes */
enum
{
    ALIGNMENT      = 8,
    HEADER_SIZE    = sizeof(Header),
    MIN_BLOCK_SIZE = HEADER_SIZE + ALIGNMENT,
};

Header* heap_start = NULL;          //placeholder for heap
static size_t heap_size = 1024;     // total heap size

/* Aligns the block size by 8-bytes | block_size = align(payload + header_size) */
static size_t align(size_t size)
{
    return (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}

static void show_header(Header* h)
{
    printf("\n[Block Address: %p]\n"
                 "[Size: %lu]\n"
                 "[Allocation: %zu]\n"
                 "[Prev Address: %p]\n",
                 (void*)h, h->size, (size_t) h->allocated, (void*)h->prev);
}

/* Set the Heap Block Values of size and allocation */
static void set_header(Header* h, size_t size, size_t allocated, Header* prev)
{
    h->size = size;
    h->allocated = allocated;
    h->prev = prev;
}

/* Gives the pointer to next heap block in memory.
 *
 * Why cast block to (char*) and back to (Header*)?
 * Because of pointer arithmetic, block + 1 would move us by the sizeof(Header) which is 16.
 * However, we would stay inside the same block and point to the payload. [Header(16)|Payload(8+)]
 * Casting block into (char*) means we can move not by sizeof(Header) but byte-by-byte since char is 1 byte.
 * Convert back into (Header*) so memory at that address can be interpreted as the next block's header.
 */

static Header* next_block(Header* block)
{
    return (Header*)((char*)block + block->size);
}

int heap_init(size_t size)
{
    // Let OS choose address, size to allocate, can read and write, private, no file, no file descriptor
    void* memory = mmap(NULL,
                        size,
                        PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS,
                        -1, 0);

    if (memory == MAP_FAILED)
    {
        perror("mmap failed");
        exit(1);
    }

    heap_start = (Header*)memory;                                           // assign global heap_block to the start of the heap
    size_t size_of_heap = size - HEADER_SIZE;                               // aligning the space but taking account for sentinel header
    set_header(heap_start, size_of_heap, NULL);                      // set header

    show_header(heap_start);

    Header* sentinel_block = next_block(heap_start);                        // create sentinel/terminal block
    size_t sentinel_size = 0;
    set_header(sentinel_block, sentinel_size | ALLOC_BIT, NULL);     // set conditions of sentinel block

    show_header(sentinel_block);
}

void show_heap()
{
    printf("\n========== HEAP DUMP ==========\n");
    Header* curr = heap_start;
    while (GET_SIZE(curr) != 0)
    {
        printf("\n[Alloc Address: %p]\n"
                 "[Size: %lu]\n"
                 "[Allocation: %lu]\n"
                 "[Prev Address: %p]\n",
                 (void*)curr, GET_SIZE(curr), IS_ALLOCATED(curr), (void*)curr->prev);

        curr = next_block(curr);
    }
    printf("\n[Sentinel Address: %p]\n"
                 "[Size: %lu]\n"
                 "[Allocation: %lu]\n"
                 "[Prev Address: %p]\n",
                 (void*)curr, GET_SIZE(curr), IS_ALLOCATED(curr), (void*)curr->prev);

    printf("================================\n\n");

}

Header* find_block(size_t alloc_size)
{
    if (heap_start == NULL)
    {
        return NULL;                                                    //ERROR MESSAGE NO HEAP INIT
    }

    Header* curr = heap_start;                                          // curr is start of heap
    while (GET_SIZE(curr) != 0)                                         // traverse heap until we hit sentinel block
    {
        if (GET_SIZE(curr) >= alloc_size && IS_ALLOCATED(curr) == 0)    // check if block has enough space and is not allocated
        {
            return curr;                                                // return the current block
        }
        curr = next_block(curr);                                        // go to the next block
    }
    return NULL;                                                        //REACHED SENTINEL BLOCK
}

void split_block(Header* block, size_t alloc_size)
{
    Header* new_block = (Header*)((char*)block + alloc_size);              // new block is assigned after the founded block in memory
    set_header(new_block, GET_SIZE(block) - alloc_size, block);     // assign new block with remaining size and not allocated

    set_header(block, alloc_size | ALLOC_BIT, block->prev);
}

void coalesce(Header* block)
{
    Header* merge_start = block;                                    // start at payload header
    size_t merge_size = GET_SIZE(block);                            // size

    if (block->prev != NULL && !IS_ALLOCATED(block->prev))
    {
        merge_start = block->prev;                                  // if prev block is free then start merging from that block
        merge_size = GET_SIZE(merge_start) + GET_SIZE(block);       // eat the block in front
    }

    Header* next_h = next_block(block);                             // get next block
    if (GET_SIZE(next_h) != 0 && !IS_ALLOCATED(next_h))             // check if not sentinel and is free
    {
        merge_size += GET_SIZE(next_h);                             // eat this block
    }

    merge_start->size_and_alloc = merge_size;                       // set the size of merge block consuming the free blocks

    Header* block_after = next_block(merge_start);                  // fix block prev pointer to correct block
    block_after->prev = merge_start;

}

void free(void* payload_ptr)
{
    if (payload_ptr == NULL) return;

    Header* block = (Header*)((char*)payload_ptr - HEADER_SIZE);    // we get header address
    block->size_and_alloc &= ~ALLOC_BIT;                            // set allocation to 0

    bool need_coalesce = false;                                     // check if we need to coalesce

    if (block->prev != NULL && !IS_ALLOCATED(block->prev))          // check prev block
    {
        need_coalesce = true;                                       // set coalesce to true and run coalesce
    } else
    {
        Header* next = next_block(block);                           // check if next block needs coalesce
        if (GET_SIZE(next) != 0 && !IS_ALLOCATED(next))
        {
            need_coalesce = true;                                   // if true then run coalesce o/w no coalescing needed
        }
    }

    if (need_coalesce)  // check if needed
    {
        coalesce(block);
    }

    printf("Alloc has been freed\n");
}

void* alloc(size_t payload)
{
    size_t total_block_size = align(payload + HEADER_SIZE);
    Header* free_block = find_block(total_block_size);

    if (free_block == NULL)
    {
        fprintf(stderr, "NO MORE MEMORY\n");
        return NULL;
    }
    if ((GET_SIZE(free_block) - total_block_size) >= MIN_HEADER_SIZE)
    {
        split_block(free_block, total_block_size);
    } else
    {
        set_header(free_block, total_block_size | ALLOC_BIT, free_block->prev);
    }
    return (void*)((char*)free_block + HEADER_SIZE);
}

void heap_destroy()
{
    munmap(heap_start, heap_size);
}

int main(int argc, char *argv[]) {

    heap_init(heap_size);

    void* one = alloc(1);
    void* two = alloc(9);
    void* three = alloc(25);
    void* five = alloc(100);

    show_heap();

    //free(one);
    free(two);

    show_heap();

    heap_destroy();

    return 0;
}