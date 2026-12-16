.RECIPEPREFIX = >
CC      = arm-none-eabi-gcc
CFLAGS  = -mcpu=cortex-m3 -mthumb -O0 -g -Wall -ffreestanding
LDFLAGS = -T linker.ld -nostdlib
SRCS    = src/startup.c src/main.c src/ringbuf.c src/shell.c
HDRS    = src/ringbuf.h src/shell.h

.PHONY: all run debug test test_ringbuf test_shell clean

all: build/fw.elf

build/fw.elf: $(SRCS) $(HDRS) linker.ld
> mkdir -p build
> $(CC) $(CFLAGS) $(LDFLAGS) $(SRCS) -o $@

run: build/fw.elf
> qemu-system-arm -M mps2-an385 -nographic -kernel build/fw.elf

debug: build/fw.elf
> qemu-system-arm -M mps2-an385 -nographic -kernel build/fw.elf -s -S

test: test_ringbuf test_shell

test_ringbuf: test/test_ringbuf.c src/ringbuf.c src/ringbuf.h
> mkdir -p build
> gcc -Wall -Wextra -Isrc test/test_ringbuf.c src/ringbuf.c -o build/test_ringbuf
> ./build/test_ringbuf

test_shell: test/test_shell.c src/shell.c src/shell.h
> mkdir -p build
> gcc -Wall -Wextra -Isrc test/test_shell.c src/shell.c -o build/test_shell
> ./build/test_shell

clean:
> rm -rf build
