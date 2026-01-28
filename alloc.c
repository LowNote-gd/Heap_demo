/* alloc.c */
#include "alloc.h"

extern char memory_space[];     // start of heap
extern size_t heap_size;        // total heap size

Header* heap_block = NULL;      //placeholder for heap
//Header* sentinel_block = NULL;  //placeholder for sentinel block

Header* get_sentinel()
{
    Header* curr = heap_block;
    while (curr->size != 0)
    {
        curr = next_block(curr);
    }
    return curr;
}

void heap_init(void* heap, size_t heap_size)
{
    heap_block = (Header*)heap;
    size_t usable_size = align(heap_size - HEADER_SIZE);
    set_header(heap_block, usable_size, 0);
    printf("[Heap Block Address: %p]\n", (void*)heap_block);
    printf("[Heap Size: %lu]\n[Heap Allocation: %d]\n", heap_block->size, heap_block->allocated);

    Header* sentinel_block = get_sentinel();
    set_header(sentinel_block, 0, 1);
    printf("\n[Sentinel Block Address: %p]\n", (void*)sentinel_block);
    printf("[Sentinel Size: %lu]\n[Sentinel Allocation: %d]\n", sentinel_block->size, sentinel_block->allocated);
}

Header* find_block(size_t size_required)
{
    if (heap_block == NULL)
    {
        return NULL; //ERROR MESSAGE NO HEAP START
    }

    Header* curr = heap_block;
    while (curr->size != 0)
    {
        if (curr->size >= size_required && curr->allocated == 0)
        {
            printf("\n[Free Block Address: %p]\n", (void*)curr);
            printf("[Size: %lu]\n[Alloc: %d]\n", curr->size, curr->allocated);

            return curr;
        }
        curr = next_block(curr);
    }
    return get_sentinel(); //REACHED SENTINEL BLOCK
}

void split_block(Header* block, size_t required)
{
    Header* test = get_sentinel();
    size_t block_size = get_size(block);

    Header* new_block = (Header*)((char*)block + required);
    set_header(new_block, block_size - required, 0);
    printf("\n[New Block Address: %p]\n", (void*)new_block);
    printf("[SIZE: %lu]\n[ALLOCATION: %d]\n", new_block->size, new_block->allocated);

    printf("\n[Sentinel Block Address: %p]\n", (void*)test);
    printf("[Sentinel Size: %lu]\n[Sentinel Allocation: %d]\n", test->size, test->allocated);


    set_header(block, required, 1);
    printf("\n[Block Address: %p]\n", (void*)block);
    printf("[Size: %lu]\n[Allocation: %d]\n", block->size, block->allocated);

    printf("\n[Sentinel Block Address: %p]\n", (void*)test);
    printf("[Sentinel Size: %lu]\n[Sentinel Allocation: %d]\n", test->size, test->allocated);

}

void* alloc(size_t payload)
{
    size_t required = align(payload + HEADER_SIZE);
    Header* free_block = find_block(required);

    if (free_block == get_sentinel())
    {
        printf("NO MORE MEMORY\n");
        return (void*) 0;
    }
    if ((free_block->size - required) >= MIN_BLOCK_SIZE)
    {
        printf("We can split the block\n");
        split_block(free_block, required);
    } else
    {
        set_header(free_block, required, 1);
    }
    return (void*)((char*)free_block + HEADER_SIZE);
}

int main(int argc, char *argv[]) {

    void* fake_heap = (void*)memory_space;
    heap_init(fake_heap, heap_size);
    Header* alloc_one = alloc(9);
    Header* info = (Header*)((char*)alloc_one - HEADER_SIZE);

    printf("\n[ALLOC ONE ADDRESS: %p]\n", (void*)alloc_one - HEADER_SIZE);
    printf("[ALLOC ONE SIZE: %lu]\n[ALLOCATION: %d]\n", info->size, info->allocated);


    return 0;
}