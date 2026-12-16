# Heap Demo (Refactoring)
The purpose of this project is to refactor the current existing heap demo, and fix any existing problems found in the program.

**What Heap Demo is about:**
- A small heap allocator that works like a simplified malloc/free.
- Gets one fixed chunk of memory (1024 bytes) from the operating system with mmap().
- Splits that chunk into blocks. Each block starts with a 16-byte header.
- alloc() finds the first free block big enough (first-fit), splitting it if there is leftover space.
- free() marks a block as free and coalesces (merges) it with free neighbors.
- show_heap() prints every block so you can watch the heap change.

**Current Problems:**
1. split_block() leaves a stale "prev" pointer
2. Allocating without a split shrinks the block in alloc()
3. Defining free() replaces the C library's free
4. No checks on free()
5. heap_destroy() ignores the size passed to heap_init()
6. Fixed heap size
7. Fixes to coding style