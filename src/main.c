#include <stdint.h>

/* MPS2-AN385 FPGAIO LED0 register (matches LED_ADDR in Makefile) */
#define LED_REG (*(volatile uint32_t *)0x40028000u)

/* .rodata: stored in FLASH, never copied to RAM */
static const char kFirmwareBanner[] = "Cortex-M3 Bare-Metal";
static const uint32_t kLedPattern[] = {0x1u, 0x2u, 0x3u, 0x0u};

/* .data: initial value stored in FLASH, copied to RAM by Reset_Handler */
volatile uint32_t g_data_seed = 0xCAFEBABEu;

/* .bss: zero-initialized in RAM by Reset_Handler */
volatile uint32_t g_tick_count;
volatile uint32_t g_banner_checksum;

static void delay_cycles(volatile uint32_t cycles) {
    while (cycles--) {
        __asm volatile("nop");
    }
}

int main(void) {
    /* Touch .rodata and .data so all sections are exercised at runtime */
    uint32_t checksum = g_data_seed;
    for (uint32_t i = 0; kFirmwareBanner[i] != '\0'; i++) {
        checksum += (uint32_t)kFirmwareBanner[i];
    }
    g_banner_checksum = checksum;

    /* Trigger SVCall (lands in Default_Handler) to inspect hardware stacking */
    __asm volatile("svc #0");

    uint32_t pattern_len = (uint32_t)(sizeof(kLedPattern) / sizeof(kLedPattern[0]));

    while (1) {
        LED_REG = kLedPattern[g_tick_count % pattern_len];
        g_tick_count++;
        delay_cycles(500000u);
    }

    return 0;
}
