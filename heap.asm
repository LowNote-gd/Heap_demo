bits 64
global memory_space     ; export heap address to C
global heap_size        ; export heap size to C
%define HEAP_BYTES 1024 ; full heap size

Section .bss
    _memspace:
        resb HEAP_BYTES ; reserves HEAP_BYTES bytes

Section .data
    memory_space:
        dq _memspace    ; pointer to start of heap

    heap_size:
        dq HEAP_BYTES   ; store the heap size

Section .note.GNU-stack noalloc