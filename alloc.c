/* alloc.c */
#include "alloc.h"

static char heap_space[1024];       // start of heap
static size_t heap_size = 1024;     // total heap size

Header* heap_start = NULL;          //placeholder for heap

void heap_init(void* heap, size_t size)
{
    heap_start = (Header*)heap;                                             // assign global heap_block to the start of the heap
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
    printf("\nFind Block:\n");
    if (heap_start == NULL)
    {
        return NULL;                                                    //ERROR MESSAGE NO HEAP INIT
    }

    Header* curr = heap_start;                                          // curr is start of heap
    while (GET_SIZE(curr) != 0)                                         // traverse heap until we hit sentinel block
    {
        if (GET_SIZE(curr) >= alloc_size && IS_ALLOCATED(curr) == 0)    // check if block has enough space and is not allocated
        {
            show_header(curr);

            return curr;                                                // return the current block
        }
        curr = next_block(curr);                                        // go to the next block
    }
    return NULL;                                                        //REACHED SENTINEL BLOCK
}

void split_block(Header* block, size_t alloc_size)
{
    printf("\nSplit Block:\n");

    Header* new_block = (Header*)((char*)block + alloc_size);              // new block is assigned after the founded block in memory
    set_header(new_block, GET_SIZE(block) - alloc_size, block);     // assign new block with remaining size and not allocated

    show_header(new_block);

    set_header(block, alloc_size | ALLOC_BIT, block->prev);

    show_header(block);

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

    printf("\nAlloc Block: \n");
    if (free_block == NULL)
    {
        fprintf(stderr, "NO MORE MEMORY\n");
        return NULL;
    }
    if ((GET_SIZE(free_block) - total_block_size) >= MIN_HEADER_SIZE)
    {
        printf("We can split the block\n");
        split_block(free_block, total_block_size);
    } else
    {
        set_header(free_block, total_block_size | ALLOC_BIT, free_block->prev);
    }
    return (void*)((char*)free_block + HEADER_SIZE);
}

int main(int argc, char *argv[]) {

    void* fake_heap = (void*)heap_space;
    heap_init(fake_heap, heap_size);

    void* one = alloc(1);
    void* five = alloc(968);

    show_heap();

    //free(one);
    //free(two);

    //show_heap();

    return 0;
}