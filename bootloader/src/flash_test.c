#include "stm32f4xx.h"
#include "memory_map.h"
#include "flash.h"
#include "uart.h"
#include "log.h"

#define TEST_ADDR   SLOT_B_START        /* 0x08080000 = start of sector 8 (Slot B) */
#define TEST_WORDS  256                 /* 256 words = 1 KB */

/* The DWT cycle counter counts CPU clock cycles: a free stopwatch */
static void stopwatch_start(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* power the debug/trace unit */
    DWT->CYCCNT = 0;                                   /* reset the count */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;               /* start counting */
}

static uint32_t stopwatch_ms(void)
{
    return DWT->CYCCNT / 16000u;                       /* 16 MHz -> 16 000 cycles per ms */
}

void flash_test_command(char c)
{
    int sector = flash_sector_of(TEST_ADDR);

    switch (c) {
    case 'e': {                                        /* erase the test sector */
        log_printf("test: erasing sector %d at 0x%08lx...\n", sector, (unsigned long)TEST_ADDR);
        uart_flush();
        GPIOD->ODR |= (1u << 14);                      /* red LED on = erase running */
        stopwatch_start();
        flash_unlock();
        int rc = flash_erase_sector((uint32_t)sector);
        flash_lock();
        uint32_t ms = stopwatch_ms();
        GPIOD->ODR &= ~(1u << 14);
        log_printf("test: erase %s in %lu ms\n", rc == 0 ? "OK" : "FAILED", (unsigned long)ms);
        break;
    }
    case 'w': {                                        /* write 1 KB counting pattern */
        uint32_t buf[TEST_WORDS];
        for (uint32_t i = 0; i < TEST_WORDS; i++) buf[i] = i;
        stopwatch_start();
        flash_unlock();
        int rc = flash_write(TEST_ADDR, (const uint8_t *)buf, sizeof buf);
        flash_lock();
        uint32_t ms = stopwatch_ms();
        log_printf("test: write 1 KB %s in %lu ms\n", rc == 0 ? "OK" : "FAILED", (unsigned long)ms);
        break;
    }
    case 'r': {                                        /* read back and check */
        volatile uint32_t *p = (volatile uint32_t *)TEST_ADDR;
        uint32_t bad = 0;
        for (uint32_t i = 0; i < TEST_WORDS; i++) {
            if (p[i] != i) bad++;
        }
        log_printf("test: first words %08lx %08lx %08lx %08lx, mismatches %lu/%d\n",
                   (unsigned long)p[0], (unsigned long)p[1], (unsigned long)p[2],
                   (unsigned long)p[3], (unsigned long)bad, TEST_WORDS);
        break;
    }
    case 'x': {                                        /* try to erase the bootloader */
        flash_unlock();
        int rc = flash_erase_sector(0);
        flash_lock();
        log_printf("test: erase sector 0 -> %s (expected REFUSED)\n", rc == 0 ? "DONE?!" : "REFUSED");
        break;
    }
    default:
        log_printf("test: keys: e=erase  w=write  r=read  x=try erase bootloader\n");
        break;
    }
}