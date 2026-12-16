#ifndef RINGBUF_H
#define RINGBUF_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Single-producer / single-consumer ring buffer.
 * Producer = UART RX interrupt (calls rb_put).
 * Consumer = main loop (calls rb_get).
 *
 * Design rules:
 *  - RB_SIZE must be a power of 2.
 *  - head and tail are FREE-RUNNING counters: they only ever increase
 *    (and wrap naturally at 2^32). They are never reset to 0 when they
 *    reach RB_SIZE.
 *  - Slot to use = counter & (RB_SIZE - 1).
 *  - Number of bytes stored = head - tail.
 *  - Empty when head == tail. Full when head - tail == RB_SIZE.
 *  - Only the producer writes head. Only the consumer writes tail.
 *    That is why no lock is needed on a single core.
 */
#define RB_SIZE 64u
_Static_assert((RB_SIZE & (RB_SIZE - 1)) == 0, "RB_SIZE must be a power of 2");

typedef struct {
    volatile uint8_t  buf[RB_SIZE];
    volatile uint32_t head;   /* next slot to write (producer only) */
    volatile uint32_t tail;   /* next slot to read  (consumer only) */
} ringbuf_t;


void     rb_init(ringbuf_t *rb);
bool     rb_put(ringbuf_t *rb, uint8_t byte);   /* false if full  */
bool     rb_get(ringbuf_t *rb, uint8_t *byte);  /* false if empty */
uint32_t rb_count(const ringbuf_t *rb);

#endif
