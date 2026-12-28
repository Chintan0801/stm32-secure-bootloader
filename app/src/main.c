#include "stm32f4xx.h"
#include "shared_ram.h"
#include "uart.h"
#include "log.h"

#define APP_VERSION "1.0.0"

static void delay(volatile uint32_t n) { while (n--) { } }

static void request_update(void)
{
    log_printf("app: update requested, resetting into bootloader\n");
    uart_flush();

    g_shared.magic = SHARED_MAGIC;
    g_shared.request = REQ_ENTER_UPDATE;
    NVIC_SystemReset();
}


int main(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOAEN;
    GPIOD->MODER &= ~(3u << (15 * 2));
    GPIOD->MODER |=  (1u << (15 * 2));          /* PD15 blue = output */
    uart_init();

    char slot = (g_shared.magic == SHARED_MAGIC && g_shared.boot_slot == 1) ? 'B' : 'A';
    log_printf("app: version=%s slot=%c reset=0x%lx\n", APP_VERSION, slot, (unsigned long)g_shared.reset_cause);
    log_printf("app: press 'u' or the blue button to request an update\n");

    for (;;) 
    {
        GPIOD->ODR ^= (1u << 15);               /* blue blink: app running */

        for (int i = 0; i < 80; i++)
        {         
            delay(10000);
            int c = uart_getc_nonblocking();

            if (c == 'u' || (GPIOA->IDR & 1u)) 
            {
                request_update();
            }
        }
    }
}