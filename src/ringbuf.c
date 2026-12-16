#include "ringbuf.h"

void     rb_init(ringbuf_t *rb){
    rb->head=0;
    rb->tail=0;
} 

uint32_t rb_count(const ringbuf_t *rb){
    return rb->head-rb->tail;
}

bool     rb_put(ringbuf_t *rb, uint8_t byte){
    if(rb_count(rb)==(uint32_t)RB_SIZE)return false;
    rb->buf[(rb->head)&(RB_SIZE-1)]=byte;
    rb->head++;
    return true;
}

bool     rb_get(ringbuf_t *rb, uint8_t *byte){
    if(rb_count(rb)==0)return false;
    *byte=rb->buf[(rb->tail)&(RB_SIZE-1)];
    rb->tail++;
    return true;
}
