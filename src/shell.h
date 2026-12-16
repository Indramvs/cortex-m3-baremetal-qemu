#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>
#include <stdbool.h>

/* Hardware access is passed in, so the shell can be unit-tested on the
 * host with fake functions and run on the target with real ones. */
typedef struct {
    void     (*puts)(const char *s);     /* print a string        */
    uint32_t (*uptime_s)(void);          /* seconds since boot    */
    uint32_t (*read32)(uint32_t addr);   /* read one 32-bit word  */
} shell_io_t;

/* Parse "0x" or "0X" followed by 1 to 8 hex digits (0-9, a-f, A-F).
 * Nothing else allowed: no spaces, no extra characters.
 * Success: set *out, return true. Failure: return false, leave *out alone. */
bool parse_hex(const char *s, uint32_t *out);

/* Run one command line (no newline at the end). Output per command:
 *   ""                    -> prints nothing
 *   "help"                -> "commands: help, uptime, peek 0x<addr>\n"
 *   "uptime"              -> "uptime: <N> s\n"
 *   "peek 0x<addr>"       -> "0x<ADDR>: 0x<VALUE>\n"  (8 uppercase hex digits each)
 *   "peek" or bad address -> "usage: peek 0x<addr>\n"
 *   peek, addr not /4     -> "error: address must be 4-byte aligned\n"
 *   anything else         -> "unknown command: <line>\n"
 * "peek" and its address are separated by exactly one space. */
void shell_exec(const shell_io_t *io, const char *line);

/* Number formatting helpers */
void fmt_u32(uint32_t v, char out[11]);    /* decimal, e.g. "42"       */
void fmt_hex32(uint32_t v, char out[11]);  /* e.g. "0x2000ABCD"        */

#endif
