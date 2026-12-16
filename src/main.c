#include <stdint.h>
#include "ringbuf.h"
#include "shell.h"

/* CMSDK APB UART0 */
#define UART0_BASE      0x40004000u
#define UART0_DATA      (*(volatile uint32_t *)(UART0_BASE + 0x0))
#define UART0_STATE     (*(volatile uint32_t *)(UART0_BASE + 0x4))
#define UART0_CTRL      (*(volatile uint32_t *)(UART0_BASE + 0x8))
#define UART0_INTCLEAR  (*(volatile uint32_t *)(UART0_BASE + 0xC))
#define UART0_BAUDDIV   (*(volatile uint32_t *)(UART0_BASE + 0x10))
#define STATE_TXFULL    (1u << 0)
#define STATE_RXFULL    (1u << 1)
#define CTRL_TX_EN      (1u << 0)
#define CTRL_RX_EN      (1u << 1)
#define CTRL_RX_INTEN   (1u << 3)
#define INT_RX          (1u << 1)
#define BAUDDIV_115200  217u            /* 25 MHz / 115200; must be set before CTRL */

/* NVIC (architectural) */
#define NVIC_ISER0      (*(volatile uint32_t *)0xE000E100u)
#define UART0_RX_IRQn   0

/* SysTick */
#define SYST_BASE       0xE000E010u
#define SYST_CSR        (*(volatile uint32_t *)(SYST_BASE + 0x0))
#define SYST_RVR        (*(volatile uint32_t *)(SYST_BASE + 0x4))
#define SYST_CVR        (*(volatile uint32_t *)(SYST_BASE + 0x8))
#define TICK_RELOAD     249999u         /* 25 MHz / 250000 = 100 Hz -> 10 ms tick */

volatile uint32_t ticks;
static ringbuf_t rx_rb;

void SysTick_Handler(void)   { ticks++; }

void UART0_RX_Handler(void)
{
    UART0_INTCLEAR = INT_RX;
    while (UART0_STATE & STATE_RXFULL)
        rb_put(&rx_rb, (uint8_t)UART0_DATA);
}

static void uart_putc(char c)
{
    while (UART0_STATE & STATE_TXFULL) { }
    UART0_DATA = (uint32_t)c;
}

static void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s++);
    }
}

/* ---- hardware access for the shell ---- */
static uint32_t hw_uptime_s(void)        { return ticks / 100; }
static uint32_t hw_read32(uint32_t addr) { return *(volatile uint32_t *)(uintptr_t)addr; }

static const shell_io_t io = { uart_puts, hw_uptime_s, hw_read32 };

/* ---- line input ---- */
#define LINE_MAX 64
static char line[LINE_MAX];
static uint32_t len;

static void handle_char(uint8_t c)
{
    if (c == '\r') {                      /* Enter */
        uart_puts("\n");
        line[len] = '\0';
        shell_exec(&io, line);
        len = 0;
        uart_puts("> ");
    } else if (c == 0x7F || c == 0x08) {  /* Backspace (DEL or BS) */
        if (len > 0) {
            len--;
            uart_puts("\b \b");           /* back, overwrite with space, back */
        }
    } else if (c >= 0x20 && c < 0x7F) {   /* printable characters */
        if (len < LINE_MAX - 1) {         /* keep room for '\0' */
            line[len++] = (char)c;
            uart_putc((char)c);           /* echo */
        }
    }                                     /* anything else: ignore */
}

int main(void)
{
    rb_init(&rx_rb);

    UART0_BAUDDIV = BAUDDIV_115200;
    UART0_CTRL = CTRL_TX_EN | CTRL_RX_EN | CTRL_RX_INTEN;
    NVIC_ISER0 = (1u << UART0_RX_IRQn);

    SYST_RVR = TICK_RELOAD;
    SYST_CVR = 0;
    SYST_CSR = 0x7;

    uart_puts("boot ok - type 'help'\n> ");

    uint8_t c;
    while (1) {
        if (rb_get(&rx_rb, &c))
            handle_char(c);
    }
}
