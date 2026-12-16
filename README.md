# Bare-Metal Cortex-M3 Firmware on QEMU

Bare-metal firmware for an ARM Cortex-M3 (QEMU `mps2-an385` board), written from scratch in C with **no vendor SDK, no HAL and no C library**. I wrote the vector table, reset handler and linker script myself and drive the hardware through raw memory-mapped registers.

It boots, starts a 10 ms SysTick timer, receives UART input by interrupt into a lock-free ring buffer, and runs a small command shell:

```
boot ok - type 'help'
> help
commands: help, uptime, peek 0x<addr>
> uptime
uptime: 12 s
> peek 0x20000000
0x20000000: 0x00000000
> peek 0x2
error: address must be 4-byte aligned
> foo
unknown command: foo
```

The whole image is about **2 KB of code**.

## Architecture

```
            UART0 RX interrupt (IRQ 0)                 main loop
  keyboard ─────────────► UART0_RX_Handler ──rb_put──► [ ring buffer ] ──rb_get──► handle_char
                                                                                       │
  SysTick every 10 ms ──► SysTick_Handler: ticks++                                     ▼ Enter
                                                                       shell_exec(io, line) ──► UART0 TX
```

### Boot (`startup.c`, `linker.ld`)

- **Memory map:** 4 MB flash at `0x00000000`, 4 MB RAM at `0x20000000`. The initial stack pointer is the top of RAM.
- **Vector table:** placed first in flash by the `.vectors` section. Entry 0 is the initial SP, entry 1 is `Reset_Handler`, entry 15 is SysTick and entry 16 is IRQ 0 (UART0 RX). Unused exceptions go to a `Default_Handler` that loops forever.
- **`Reset_Handler`:** copies `.data` from its load address in flash (`_sidata`) to RAM (`_sdata`–`_edata`), zeroes `.bss`, then calls `main()`.

### Peripherals (`main.c`)

| Peripheral | Setup |
|---|---|
| **UART0** (CMSDK APB UART, `0x40004000`) | `BAUDDIV = 217` (25 MHz / 115200), set **before** enabling TX, RX and the RX interrupt in `CTRL` |
| **NVIC** | Enables IRQ 0 (UART0 RX) through `ISER0` |
| **SysTick** | Reload 249999 → 25 MHz / 250000 = 100 Hz, so one tick every 10 ms, using the processor clock with its interrupt enabled |

The RX interrupt handler clears the interrupt and drains every received byte into the ring buffer. The main loop pulls bytes out and handles line editing: echo, backspace, and Enter to run a command. Lines are limited to 63 characters.

### Ring buffer (`ringbuf.c/.h`)

A single-producer / single-consumer queue between the interrupt and the main loop, **with no locks and no interrupt disabling**:

- `head` and `tail` are free-running 32-bit counters that only ever increase. The slot index is `counter & (RB_SIZE - 1)`, and the count is `head - tail`, which stays correct even when the counters wrap past 2³².
- Only the interrupt writes `head`, and only the main loop writes `tail`, so on a single core neither can corrupt the other.
- `RB_SIZE` must be a power of 2, which a `_Static_assert` checks at compile time.
- When it's full, new bytes are dropped and the bytes already queued are kept. With `RB_SIZE = 64`, normal typing never fills it, but pasting more than 64 characters at once loses the overflow.

### Shell (`shell.c/.h`)

| Command | Output |
|---|---|
| `help` | List of commands |
| `uptime` | Seconds since boot (from SysTick) |
| `peek 0x<addr>` | Reads one 32-bit word: `0x<ADDR>: 0x<VALUE>` |

Input is checked strictly. `peek` needs `0x` followed by 1–8 hex digits and a 4-byte-aligned address. Prefixes like `hel` or `peekaboo` are rejected as unknown commands. Since the firmware links with `-nostdlib`, the string matching, hex parsing and number formatting are all written by hand.

**Testable by design:** the shell never touches hardware directly. It gets a `shell_io_t` struct of function pointers (`puts`, `uptime_s`, `read32`). On the target these are the real UART, SysTick and memory reads. In the unit tests they're fakes that record output, so the same `shell.c` is tested on the PC.

## Requirements

- `arm-none-eabi-gcc`, to build the firmware
- `qemu-system-arm`, to run it
- `gcc`, for the host unit tests
- `gdb-multiarch`, optional, for debugging

On Ubuntu:

```bash
sudo apt install gcc-arm-none-eabi qemu-system-arm gcc gdb-multiarch
```

## Build and run

```bash
make            # builds build/fw.elf
make run        # boots it in QEMU; type commands, exit with Ctrl-A then X
make test       # runs the host unit tests
make clean
```

## Tests

`make test` builds and runs two test programs on the host:

- **`test/test_ringbuf.c`**: empty after init, put/get, FIFO order, rejects writes when full without overwriting, 1000 laps around the buffer, and `head`/`tail` wrapping past `0xFFFFFFFF`.
- **`test/test_shell.c`**: hex parsing (valid, missing prefix, bad digit, too many digits, trailing space, output left untouched on failure) and the exact output of every command, including bad input, misaligned addresses and command prefixes. It also checks that a rejected `peek` never reads memory.

```
ALL TESTS PASSED
ALL SHELL TESTS PASSED
```

## Debugging with GDB

```bash
make debug                                     # QEMU waits for GDB on port 1234
gdb-multiarch build/fw.elf -ex "target remote :1234"
(gdb) break main
(gdb) continue
```

## Files

| Path | Contents |
|---|---|
| `src/startup.c` | Vector table, `Reset_Handler`, `Default_Handler` |
| `linker.ld` | Flash and RAM layout, section placement, `.data` and `.bss` symbols |
| `src/main.c` | UART, NVIC and SysTick setup, interrupt handlers, line input, main loop |
| `src/ringbuf.c/.h` | Lock-free SPSC ring buffer |
| `src/shell.c/.h` | Command parser and output formatting |
| `test/` | Host unit tests |
| `Makefile` | Firmware build, QEMU run and debug, tests |
