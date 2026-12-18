/* alloc.h */
#pragma once

#include <stddef.h>

typedef struct heap Heap;

/* Return false if mmap fails */
Heap*   heap_create(size_t size);
/* Return payload ptr that was allocated */
void* heap_alloc(size_t size);
/* Frees the block of allocated memory in heap */
void  heap_free(void* ptr);
/* Destroys the entire heap */
void  heap_destroy(void);
/* Prints out every heap block */
void  heap_dump(void);
/* True if heap is consistent for tests */
int   heap_check(void);