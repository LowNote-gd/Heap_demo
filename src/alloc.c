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
typedef struct header   // 16 bytes
{
    size_t size      : 63;      // 63 bits for the size
    size_t allocated : 1;       // 1 bit for the flag.
    struct header* prev;        // 8 bytes
} Header;
/* Heap struct that tracks the size, start, and end of the heap
 *
 * Why use a struct instead of a global variable?
 * Instead of using a global variable to point to the heap, which could possibly be changed.
 * We can just have it as a struct with heap information and ability to have multiple heaps.
 */
struct heap    // 24 bytes
{
    size_t  heap_size;
    Header* heap_start;
    Header* heap_sentinel;
};
/* Helps compute the header sizes */
enum
{
    UNALLOCATED    = 0,
    ALLOCATED      = 1,
    ALIGNMENT      = 8,
    HEAP_META      = sizeof(Heap),
    HEADER_SIZE    = sizeof(Header),
    MIN_BLOCK_SIZE = HEADER_SIZE + ALIGNMENT,
};

/* Return newly created heap */
Heap* heap_create(size_t size);
/* Return payload ptr that was allocated */
void* heap_alloc(Heap* h, size_t size);
/* Frees the block of allocated memory in heap */
void  heap_free(Heap* h, void* ptr);
/* Destroys the entire heap */
void  heap_destroy(Heap* h);
/* Prints out every heap block */
void  heap_dump(Heap* h);
/* True if heap is consistent for tests */
int   heap_check(Heap* h);

/* Assigns a block of memory from the heap */
static void    set_header(Header* h, size_t size, size_t allocated, Header* prev);
/* Keeps the block size 8-byte aligned */
static size_t  align(size_t size);
/* Gets the next block from current position in heap */
static Header* next_block(Header* block);
/* Find block in heap that has enough space for given size */
static Header* find_block(Heap* h, size_t size);
/* Splits heap from given block so that whatever comes after block is still unallocated */
static void    split_block(Header* block, size_t alloc_size);
/* Returns the payload pointer */
static void*   to_payload(Header* block);
/* Returns the header pointer */
static Header* to_header(void* payload);
/* Adds together the free unallocated blocks */
static void coalesce(Header* block);
/* Prints out the information of a header */
static void print_block(Header* h);

Heap* heap_create(size_t size)
{
    // size is too small for heap struct, first block, and sentinel block
    if (size < (HEAP_META + MIN_BLOCK_SIZE + HEADER_SIZE)) { return nullptr; }
    // makes sure size is 8-byte aligned
    size = align(size);

    // Let OS choose address, size to allocate, can read and write, private, no file, no file descriptor
    void* memory = mmap(NULL,
                        size,
                        PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS,
                        -1, 0);
    // exit program if mmap failed
    if (memory == MAP_FAILED)
    {
        perror("mmap failed");
        exit(1);
    }
    // assign allocated memory space to heap struct
    Heap* h = (Heap*) memory;
    h->heap_size = size;
    // make sure first block memory starts after heap struct
    h->heap_start = (Header*)((char*) memory + HEAP_META);
    // make sure sentinel block memory is at the end of heap with enough space for header
    h->heap_sentinel = (Header*)((char*) memory + size - HEADER_SIZE);
    // get the difference of bytes between the start and sentinel blocks (which is the size of start)
    size_t start_size = (size_t)((char*)h->heap_sentinel - (char*)h->heap_start);
    size_t sentinel_size = 0;
    // set up the regions of free space and where it ends
    set_header(h->heap_start, start_size, UNALLOCATED, nullptr);
    set_header(h->heap_sentinel, sentinel_size, ALLOCATED, nullptr);    // come back to decide whether it points to heap_start

    return h;
}

void* heap_alloc(Heap* h, size_t size) {
    // checks if heap is created and size is within range of heap size
    if (h == nullptr || (size < 1 || size > h->heap_size)) { return nullptr; }
    // clarifies that allocated size includes the header and payload size
    // make sure it is 8-byte aligned
    size_t block_size = align(size + HEADER_SIZE);
    // find unallocated block in heap
    Header* free_block = find_block(h, block_size);
    // checks if an unallocated block in heap is found
    if (free_block == nullptr) { return nullptr; }
    // assigns values to block in heap
    set_header(free_block, block_size, ALLOCATED, free_block->prev);
    // get the payload ptr of recent assigned block
    // we don't want the user to have a ptr of header struct metadata (they can manipulate the data)
    void* payload_ptr = to_payload(free_block);

    return payload_ptr;
}

void heap_free(Heap* h, void* ptr)
{
    // check if heap or ptr is null
    if (h == nullptr || ptr == nullptr) { return; }
    // check if ptr is within heap memory
    if ((char*) ptr < (char*) h->heap_start || (char*) ptr > (char*) h->heap_sentinel) { return; }
    // find the given ptr and check if it's a valid payload ptr in heap
    // by traversing through heap
    Header* curr = h->heap_start;
    Header* end  = h->heap_sentinel;

    while (curr != end)
    {
        void* payload_ptr = to_payload(curr);
        // free up block
        if (payload_ptr == ptr)
        {
            curr->allocated = 0;
        }
        // go to next block is ptr was not found
        curr = next_block(curr);
    }
}

void heap_destroy(Heap* h)
{
    // checks if heap is null
    if (h == nullptr) { return; }
    // releases mapped memory and checks if failed
    if (munmap(h, h->heap_size) == -1)
    {
        perror("munmap failed.");
        return;
    }
    // assign h to nullptr so it's not dangling
    h = nullptr;
}


void heap_dump(Heap* h) {
    if (h == nullptr) { return; }

    Header* curr = h->heap_start;
    Header* end  = h->heap_sentinel;
    // prints every block in heap until it reaches sentinel
    while (curr != end) {
        print_block(curr);
        curr = next_block(curr);
    }
}
/* Aligns the block size by 8-bytes | block_size = align(payload + header_size) */
static size_t align(size_t size)
{
    return (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}

static void print_block(Header* h)
{
    printf("\n[Block Address: %p]\n"
                 "[Size: %zu]\n"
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

int heap_create(size_t size)
{


    heap_start = (Header*)memory;                                           // assign global heap_block to the start of the heap
    size_t size_of_heap = size - HEADER_SIZE;                               // aligning the space but taking account for sentinel header
    set_header(heap_start, size_of_heap, NULL);                      // set header

    print_block(heap_start);

    Header* sentinel_block = next_block(heap_start);                        // create sentinel/terminal block
    size_t sentinel_size = 0;
    set_header(sentinel_block, sentinel_size | ALLOC_BIT, NULL);     // set conditions of sentinel block

    print_block(sentinel_block);
}

void show_heap()    // heap_dump()
{
    printf("\n========== HEAP DUMP ==========\n");
    Header* curr = heap_start;
    while (curr->size != 0)
    {
        printf("\n[Alloc Address: %p]\n"
                 "[Size: %zu]\n"
                 "[Allocation: %zu]\n"
                 "[Prev Address: %p]\n",
                 (void*)curr, curr->size, (size_t) curr->allocated, (void*)curr->prev);

        curr = next_block(curr);
    }
    printf("\n[Sentinel Address: %p]\n"
                 "[Size: %zu]\n"
                 "[Allocation: %zu]\n"
                 "[Prev Address: %p]\n",
                 (void*)curr, curr->size, (size_t) curr->allocated, (void*)curr->prev);

    printf("================================\n\n");

}

Header* find_block(size_t size)
{
    if (heap_start == NULL)
    {
        return NULL;                                                    //ERROR MESSAGE NO HEAP INIT
    }

    Header* curr = heap_start;                                          // curr is start of heap
    while (curr->size != 0)                                         // traverse heap until we hit sentinel block
    {
        if (curr->size >= size && curr->allocated == 0)    // check if block has enough space and is not allocated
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
    set_header(new_block, block->size - alloc_size, block);     // assign new block with remaining size and not allocated

    set_header(block, alloc_size, block->prev); // set to true
}

void coalesce(Header* block)
{
    Header* merge_start = block;                                    // start at payload header
    size_t merge_size = block->size;                            // size

    if (block->prev != NULL && !IS_ALLOCATED(block->prev))
    {
        merge_start = block->prev;                                  // if prev block is free then start merging from that block
        merge_size = merge_start->size + block->size;       // eat the block in front
    }

    Header* next_h = next_block(block);                             // get next block
    if (next_h->size != 0 && !next_h->allocated)             // check if not sentinel and is free
    {
        merge_size += next_h->size;                             // eat this block
    }

    merge_start->size = merge_size;                       // set the size of merge block consuming the free blocks

    Header* block_after = next_block(merge_start);                  // fix block prev pointer to correct block
    block_after->prev = merge_start;

}

void free(void* payload_ptr)
{
    if (payload_ptr == NULL) return;

    Header* block = (Header*)((char*)payload_ptr - HEADER_SIZE);    // we get header address
    block->allocated = 0;                            // set allocation to 0

    bool need_coalesce = false;                                     // check if we need to coalesce

    if (block->prev != NULL && !block->prev->allocated)          // check prev block
    {
        need_coalesce = true;                                       // set coalesce to true and run coalesce
    } else
    {
        Header* next = next_block(block);                           // check if next block needs coalesce
        if (next->size != 0 && !next->allocated)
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
    if ((free_block->size - total_block_size) >= MIN_BLOCK_SIZE)
    {
        split_block(free_block, total_block_size);
    } else
    {
        set_header(free_block, total_block_size, free_block->prev); // set to true
    }
    return (void*)((char*)free_block + HEADER_SIZE);
}

void heap_destroy()
{
    munmap(heap_start, heap_size);
}

int main(int argc, char *argv[]) {

    heap_create(heap_size);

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