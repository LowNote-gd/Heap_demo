/* alloc.h */
#pragma once

#include <stddef.h>

void show_heap();
void heap_init(size_t size);
void split_block(Header* block, size_t alloc_size);
void coalesce(Header* block);
void free(void* payload_ptr);
void* alloc(size_t payload);
Header* find_block(size_t alloc_size);
int main(int, char**);