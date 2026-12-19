/* alloc.h */
#pragma once

#include <stddef.h>

typedef struct heap Heap;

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