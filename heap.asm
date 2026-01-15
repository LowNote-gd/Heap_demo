bits 64
global memspace
%define Heapsize (1024*1024*1024/8)

Section .data alloc noexec write progbits
    memspace:
        dq _memspace

Section .heap alloc noexec write nobits
    _memspace:
        heapsize equ Heapsize
        resq heapsize

Section .note.GNU-stack noalloc