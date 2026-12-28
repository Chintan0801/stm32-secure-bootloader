#include "stm32f4xx.h"
#include "shared_ram.h"

static void delay(volatile uint32_t n) { while (n--) { } }

int main(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOAEN;
    GPIOD->MODER &= ~(3u << (15 * 2));
    GPIOD->MODER |=  (1u << (15 * 2));          /* PD15 blue = output */

    for (;;) 
    {
        GPIOD->ODR ^= (1u << 15);               /* blue blink: app running */
        delay(800000);

        if (GPIOA->IDR & 1u)                    /* blue button: ask for an update */
        {
            g_shared.magic = SHARED_MAGIC;
            g_shared.request = REQ_ENTER_UPDATE;
            NVIC_SystemReset();                 /* software reset into the bootloader */
        }
    }
}