/* alloc.c */
#include "alloc.h"

static char heap_space[1024];     // start of heap
static size_t heap_size = 1024;        // total heap size

Header* heap_block = NULL;      //placeholder for heap

void heap_init(void* heap, size_t size)
{
    printf("HEAP INIT:\n");
    heap_block = (Header*)heap;                         // assign global heap_block to the start of the heap
    size_t size_of_heap = align(size - HEADER_SIZE);    // aligning the space but taking account for sentinel header
    set_header(heap_block, size_of_heap, 0);    // set header
    show_header(heap_block);

    Header* sentinel_block = next_block(heap_block);            // create sentinel/terminal block
    set_header(sentinel_block, 0, 1);       // set conditions of sentinel block
    show_header(sentinel_block);
}

Header* find_block(size_t required_size)
{
    printf("\nFind Block:\n");
    if (heap_block == NULL)
    {
        return NULL;        //ERROR MESSAGE NO HEAP INIT
    }

    Header* curr = heap_block;      // curr is start of heap
    while (curr->size != 0)         // traverse heap until we hit sentinel block
    {
        if (curr->size >= required_size && curr->allocated == 0)    // check if block has enough space and is not allocated
        {
            show_header(curr);

            return curr;        // return the current block
        }
        curr = next_block(curr);    // go to the next block
    }
    return NULL; //REACHED SENTINEL BLOCK
}

void split_block(Header* block, size_t required_size)
{
    printf("\nSplit Block:\n");
    size_t block_size = block->size;    // block size of the block with enough space and is not allocated

    Header* new_block = (Header*)((char*)block + required_size);    // new block is assigned after the founded block in memory
    set_header(new_block, block_size - required_size, 0);   // assign new block with remaining size and not allocated

    show_header(new_block);

    set_header(block, required_size, 1);

    show_header(block);

}

void free(void* payload_ptr)
{
    Header* block = (void*)((char*)payload_ptr - HEADER_SIZE);
    block->size_and_flag &= ~ALLOC_BIT;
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
    if ((GET_SIZE(free_block) - total_block_size) >= MIN_BLOCK_SIZE)
    {
        printf("We can split the block\n");
        split_block(free_block, total_block_size);
    } else
    {
        set_header(free_block, total_block_size, 1);
    }
    return (void*)((char*)free_block + HEADER_SIZE);
}

int main(int argc, char *argv[]) {

    void* fake_heap = (void*)heap_space;
    heap_init(fake_heap, heap_size);

    void* one = alloc(9);
    show_alloc(one);
    free(one);
    show_alloc(one);

    void* two = alloc(6);
    show_alloc(two);


    return 0;
}