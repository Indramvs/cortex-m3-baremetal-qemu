#include <stdio.h>
#include <stdlib.h>
#include "ringbuf.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static void test_empty_after_init(void) {
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    CHECK(rb_count(&rb) == 0);
    CHECK(rb_get(&rb, &b) == false);
}

static void test_put_get_one(void) {
    ringbuf_t rb; uint8_t b = 0;
    rb_init(&rb);
    CHECK(rb_put(&rb, 0xAB) == true);
    CHECK(rb_count(&rb) == 1);
    CHECK(rb_get(&rb, &b) == true);
    CHECK(b == 0xAB);
    CHECK(rb_count(&rb) == 0);
}

static void test_fifo_order(void) {
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    for (int i = 0; i < 10; i++) rb_put(&rb, (uint8_t)i);
    for (int i = 0; i < 10; i++) { CHECK(rb_get(&rb, &b)); CHECK(b == i); }
}

static void test_full(void) {
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    for (uint32_t i = 0; i < RB_SIZE; i++) CHECK(rb_put(&rb, (uint8_t)i) == true);
    CHECK(rb_count(&rb) == RB_SIZE);
    CHECK(rb_put(&rb, 0xFF) == false);          /* must reject when full */
    CHECK(rb_get(&rb, &b) && b == 0);           /* oldest byte not overwritten */
}

static void test_wraparound(void) {
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    for (int i = 0; i < 1000; i++) {            /* goes around the buffer many times */
        CHECK(rb_put(&rb, (uint8_t)i));
        CHECK(rb_get(&rb, &b));
        CHECK(b == (uint8_t)i);
    }
    CHECK(rb_count(&rb) == 0);
}

static void test_counter_overflow(void) {
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    rb.head = rb.tail = 0xFFFFFFF0u;            /* 16 steps before uint32 wraps */
    for (int i = 0; i < 32; i++) CHECK(rb_put(&rb, (uint8_t)i));
    CHECK(rb_count(&rb) == 32);                 /* head has wrapped past 0 */
    for (int i = 0; i < 32; i++) { CHECK(rb_get(&rb, &b)); CHECK(b == i); }
    CHECK(rb_count(&rb) == 0);
}

int main(void) {
    test_empty_after_init();
    test_put_get_one();
    test_fifo_order();
    test_full();
    test_wraparound();
    test_counter_overflow();
    if (fails) { printf("%d check(s) FAILED\n", fails); return 1; }
    printf("ALL TESTS PASSED\n");
    return 0;
}
