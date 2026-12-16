#include <stdio.h>
#include <string.h>
#include "shell.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

/* ---- fake hardware ---- */
static char out[256];
static size_t out_len;
static uint32_t last_addr;
static int read_calls;

static void fake_puts(const char *s) {
    size_t n = strlen(s);
    if (out_len + n < sizeof out) { memcpy(out + out_len, s, n); out_len += n; out[out_len] = '\0'; }
}
static uint32_t fake_uptime(void) { return 42; }
static uint32_t fake_read32(uint32_t a) {
    last_addr = a; read_calls++;
    return (a == 0x20000000u) ? 0xDEADBEEFu : 0x12345678u;
}
static const shell_io_t io = { fake_puts, fake_uptime, fake_read32 };

static void run(const char *line) { out[0] = '\0'; out_len = 0; read_calls = 0; shell_exec(&io, line); }

#define EXPECT_OUT(line, expected) do { run(line); if (strcmp(out, expected) != 0) { \
    printf("FAIL %s:%d: input \"%s\"\n   got:      \"%s\"\n   expected: \"%s\"\n", \
           __FILE__, __LINE__, line, out, expected); fails++; } } while (0)

#define USAGE "usage: peek 0x<addr>\n"

static void test_parse_hex(void) {
    uint32_t v;
    CHECK(parse_hex("0x20000000", &v) && v == 0x20000000u);
    CHECK(parse_hex("0XabCD", &v) && v == 0xABCDu);
    CHECK(parse_hex("0x0", &v) && v == 0u);
    CHECK(parse_hex("0xFFFFFFFF", &v) && v == 0xFFFFFFFFu);
    CHECK(!parse_hex("20000000", &v));      /* no 0x prefix     */
    CHECK(!parse_hex("0x", &v));            /* no digits        */
    CHECK(!parse_hex("0xG1", &v));          /* bad digit        */
    CHECK(!parse_hex("0x123456789", &v));   /* 9 digits: overflow */
    CHECK(!parse_hex("0x12 ", &v));         /* trailing space   */
    v = 7;
    CHECK(!parse_hex("0x", &v) && v == 7);  /* untouched on failure */
}

static void test_shell(void) {
    EXPECT_OUT("", "");
    EXPECT_OUT("help", "commands: help, uptime, peek 0x<addr>\n");
    EXPECT_OUT("uptime", "uptime: 42 s\n");

    EXPECT_OUT("peek 0x20000000", "0x20000000: 0xDEADBEEF\n");
    CHECK(last_addr == 0x20000000u && read_calls == 1);
    EXPECT_OUT("peek 0x40004008", "0x40004008: 0x12345678\n");

    EXPECT_OUT("peek", USAGE);
    EXPECT_OUT("peek 0xZZ", USAGE);
    CHECK(read_calls == 0);                 /* must not read on bad input */
    EXPECT_OUT("peek 0x20000002", "error: address must be 4-byte aligned\n");
    CHECK(read_calls == 0);

    EXPECT_OUT("peekaboo", "unknown command: peekaboo\n");   /* not "peek"! */
    EXPECT_OUT("helpme",   "unknown command: helpme\n");
    EXPECT_OUT("hel",      "unknown command: hel\n");        /* prefix of a command */
    EXPECT_OUT("foo",      "unknown command: foo\n");
}

int main(void) {
    test_parse_hex();
    test_shell();
    if (fails) { printf("%d check(s) FAILED\n", fails); return 1; }
    printf("ALL SHELL TESTS PASSED\n");
    return 0;
}
