#include <stdint.h>

extern uint32_t _estack;
extern uint32_t _sidata, _sdata, _edata;
extern uint32_t _sbss, _ebss;

int main(void);
void SysTick_Handler(void);          /* defined in main.c */
void UART0_RX_Handler(void);       /* defined in main.c */

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;      /* copy .data */
    for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0;  /* zero .bss */
    main();
    while (1) { }
}

void Default_Handler(void) { while (1) { } }

__attribute__((section(".vectors"), used))
void (* const vector_table[])(void) = {
    (void (*)(void))&_estack,  /*  0: initial SP   */
    Reset_Handler,             /*  1: Reset        */
    Default_Handler,           /*  2: NMI          */
    Default_Handler,           /*  3: HardFault    */
    Default_Handler,           /*  4: MemManage    */
    Default_Handler,           /*  5: BusFault     */
    Default_Handler,           /*  6: UsageFault   */
    0, 0, 0, 0,                /*  7-10: reserved  */
    Default_Handler,           /* 11: SVCall       */
    Default_Handler,           /* 12: DebugMonitor */
    0,                         /* 13: reserved     */
    Default_Handler,           /* 14: PendSV       */
    SysTick_Handler,           /* 15: SysTick      */
    UART0_RX_Handler,          /* 16: IRQ 0 = UART0 RX */
};
