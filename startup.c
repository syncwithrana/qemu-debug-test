#include <stdint.h>

/* Linker-provided section boundaries (see linker.ld) */
extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

typedef void (*init_fn_t)(void);
extern init_fn_t __preinit_array_start[];
extern init_fn_t __preinit_array_end[];
extern init_fn_t __init_array_start[];
extern init_fn_t __init_array_end[];
extern init_fn_t __fini_array_start[];
extern init_fn_t __fini_array_end[];

extern int main(void);

/* Cortex-M3 System Control Block (SCB) registers */
#define SCB_VTOR  (*(volatile uint32_t *)0xE000ED08u)
#define SCB_SHCSR (*(volatile uint32_t *)0xE000ED24u)

#define SCB_SHCSR_MEMFAULTENA (1u << 16)
#define SCB_SHCSR_BUSFAULTENA (1u << 17)
#define SCB_SHCSR_USGFAULTENA (1u << 18)

void Reset_Handler(void);
void Default_Handler(void);

/* Weak core exception handlers: override in application code when needed */
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));

/*
 * Cortex-M3 Core Vector Table (placed at FLASH 0x00000000 via .isr_vector).
 * Hardware loads MSP from [0] and jumps to Reset_Handler at [1] on reset.
 * Device-specific external IRQs (IRQ0+) follow entry [15] if enabled.
 */
__attribute__((section(".isr_vector"), used))
const uint32_t vector_table[] = {
    (uint32_t)&_estack,           /*  0: Initial Main Stack Pointer (MSP) */
    (uint32_t)Reset_Handler,      /*  1: Reset */
    (uint32_t)NMI_Handler,        /*  2: Non-Maskable Interrupt */
    (uint32_t)HardFault_Handler,  /*  3: Hard Fault */
    (uint32_t)MemManage_Handler,  /*  4: Memory Management Fault */
    (uint32_t)BusFault_Handler,   /*  5: Bus Fault */
    (uint32_t)UsageFault_Handler, /*  6: Usage Fault */
    0,                            /*  7: Reserved */
    0,                            /*  8: Reserved */
    0,                            /*  9: Reserved */
    0,                            /* 10: Reserved */
    (uint32_t)SVC_Handler,        /* 11: Supervisor Call (SVCall) */
    (uint32_t)DebugMon_Handler,   /* 12: Debug Monitor */
    0,                            /* 13: Reserved */
    (uint32_t)PendSV_Handler,     /* 14: Pendable Service Call (PendSV) */
    (uint32_t)SysTick_Handler     /* 15: System Tick Timer (SysTick) */
};

static void run_fn_array(init_fn_t *start, init_fn_t *end) {
    for (init_fn_t *fn = start; fn < end; fn++) {
        (*fn)();
    }
}

/* Early hardware setup before constructors and main() */
__attribute__((weak)) void SystemInit(void) {
    /* Point VTOR explicitly to our vector table */
    SCB_VTOR = (uint32_t)vector_table;

    /* Enable dedicated MemManage, BusFault, and UsageFault exceptions */
    SCB_SHCSR |= SCB_SHCSR_MEMFAULTENA |
                 SCB_SHCSR_BUSFAULTENA |
                 SCB_SHCSR_USGFAULTENA;
}

void Reset_Handler(void) {
    /* 1. Copy .data initial values from FLASH (_sidata) to RAM (_sdata.._edata) */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* 2. Zero-initialize .bss in RAM (_sbss.._ebss) */
    for (dst = &_sbss; dst < &_ebss; dst++) {
        *dst = 0;
    }

    /* 3. Early core initialization */
    SystemInit();

    /* 4. Run C/C++ preinit and init constructors */
    run_fn_array(__preinit_array_start, __preinit_array_end);
    run_fn_array(__init_array_start, __init_array_end);

    /* 5. Enter application */
    (void)main();

    /* 6. Run destructors if main() ever returns, then halt */
    run_fn_array(__fini_array_start, __fini_array_end);
    while (1) {
        __asm volatile("wfi");
    }
}

void Default_Handler(void) {
    while (1) {
    }
}
