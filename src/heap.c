/* Address neighbours in block headers, doubly linked free list in unused
 * payload. SH3 block header remains 16 bytes. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#ifndef HEAP_BYTES
#define HEAP_BYTES (2u*1024u*1024u)
#endif
typedef struct Block Block;
struct __attribute__((aligned(8))) Block {
    size_t size;
    Block *prev,*next;
    unsigned used;
};
typedef struct {Block *prev,*next;} Links;
static union __attribute__((aligned(8))) {uint64_t align;unsigned char data[HEAP_BYTES];} heap;
static Block *available;
static int initialized;
static size_t used_bytes,peak_bytes;
size_t heap_used(void){return used_bytes;}
size_t heap_peak(void){return peak_bytes;}
size_t heap_capacity(void){return HEAP_BYTES;}
static Links* links(Block*b){return (Links*)(b+1);}
static void insert(Block*b){
    b->used=0;
    links(b)->next=available;links(b)->prev=0;
    if(available)links(available)->prev=b;
    available=b;
}
static void detach(Block*b){
    Block*l=links(b)->prev,*r=links(b)->next;
    if(l)links(l)->next=r;else available=r;
    if(r)links(r)->prev=l;
}
static void join(Block*b){
    Block*r=b->next;
    b->size+=sizeof(Block)+r->size;b->next=r->next;
    if(b->next)b->next->prev=b;
}
void *malloc(size_t n){
    if(n>HEAP_BYTES-sizeof(Block))return 0;
    if(n<sizeof(Links))n=sizeof(Links);
    n=(n+7)&~(size_t)7;
    if(!initialized){
        Block*b=(Block*)heap.data;
        b->size=HEAP_BYTES-sizeof(Block);b->prev=b->next=0;
        insert(b);initialized=1;
    }
    for(Block*b=available;b;b=links(b)->next)if(b->size>=n){
        detach(b);
        if(b->size>=n+sizeof(Block)+sizeof(Links)){
            Block*q=(Block*)((unsigned char*)(b+1)+n);
            q->size=b->size-n-sizeof(Block);
            q->prev=b;q->next=b->next;
            if(q->next)q->next->prev=q;
            b->size=n;b->next=q;insert(q);
        }
        b->used=1;used_bytes+=b->size;
        if(used_bytes>peak_bytes)peak_bytes=used_bytes;
        return b+1;
    }
    return 0;
}
void free(void*p){
    if(!p)return;
    Block*b=(Block*)p-1;
    if(!b->used)abort();
    used_bytes-=b->size;
    if(b->next&&!b->next->used){detach(b->next);join(b);}
    if(b->prev&&!b->prev->used){b=b->prev;detach(b);join(b);}
    insert(b);
}
void *calloc(size_t n,size_t s){
    if(s&&n>HEAP_BYTES/s)return 0;
    size_t size=n*s;void*p=malloc(size);
    if(p)memset(p,0,size);return p;
}
void *realloc(void*p,size_t n){
    if(!p)return malloc(n);
    if(!n){free(p);return 0;}
    Block*b=(Block*)p-1;
    if(n<=b->size)return p;
    void*q=malloc(n);
    if(!q)return 0;
    memcpy(q,p,b->size);free(p);return q;
}
