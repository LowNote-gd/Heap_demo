/* alloc.c */
#include "alloc.h"

extern heap *memspace;

header *findblock_(header *hdr, word allocation, word n) {
    if ((n + allocation) > (Maxwords - 2))
        reterr(ErrNoMem);

    bool ok = (!(hdr->w)) ? true :
        (!(hdr->allocated) && (hdr->w >= allocation)) ? true :
        false;

    if (ok)
        return hdr;
    else {
        void *mem = $v hdr + (hdr->w * 4) + 4;
        header *hdr_ = $h mem;
        word n_ = n + hdr->w;

        return findblock_(hdr_, allocation, n_);
    }

    reterr(ErrUnknown);
}

void *mkalloc(word words, header *hdr) {
    //take the address of the header and memspace we can calculate the
    void *bytesin = ($v (($v hdr) - memspace));
    word wordsin = (((word) bytesin) / 4) + 1;

    if (words > (Maxwords - wordsin)) {reterr(ErrNoMem);}

    hdr->w = words;
    hdr->allocated = true;
    void *ret = ($v hdr) + 4;
    return ret;
}

void *alloc(uint32_t bytes) {
    //If bytes is a multiple of 4 then take bytes/4 else bytes/4 + 1 Ex. (7/4)->1+1->allocate 2
    word words = (!(bytes % 4)) ? (bytes / 4) : (bytes / 4) + 1;

    header *hdr = findblock(words);
    if (!hdr)
        return $v 0;

    if (words > Maxwords) {reterr(ErrNoMem);}

    void *mem = mkalloc(words, hdr);
    if (!mem)
        return $v 0;

    return mem;
}

void show_(header *hdr) {
    header *p;
    void *mem;
    int32 n;

    for (n = 1, p = hdr; p->w; mem = $v p + ((p->w + 1) * 4), p = mem, n++)
        printf("Alloc %d = %d %s words\n",
            n, p->w, (p->allocated) ? "allocated" : "free");

    return;
}

int main(int argc, char *argv[]) {

    int8 *p;
    int8 *p2;
    int8 *p3;

    uintptr_t memes = (uintptr_t) memspace;
    printf("Memspace: 0x%" PRIxPTR "\n", memes);

    p = alloc(7);
    //uintptr_t adder = (uintptr_t)p;
    //printf("Allocated: 0x%" PRIxPTR "\n", adder);

    p2 = alloc(2000);
    //uintptr_t p2_addr = (uintptr_t) p2;
    //printf("Allocated 2: 0x%" PRIxPTR "\n", p2_addr);

    p3 = alloc(1);
    //uintptr_t p3_addr = (uintptr_t) p3;
    //printf("Allocated 3: 0x%" PRIxPTR "\n", p3_addr);

    show();

    //header *q = findblock(500);
    //if (!q) {
    //    printf("error %d\n", errno);
    //    return -1;
    //}

    //uintptr_t addr = (uintptr_t) q;

    //printf("Block: 0x%" PRIxPTR "\n", addr);

    return 0;
}