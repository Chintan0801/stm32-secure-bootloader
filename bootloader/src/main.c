#include "stm32f4xx.h"
#include "memory_map.h"

int  vector_table_valid(uint32_t vt, uint32_t slot_start, uint32_t slot_end);
void jump_to_app(uint32_t vt);

static void delay(volatile uint32_t n) 
{
    while (n--) { } 
}

int main(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;       /* clock on for port D */
    GPIOD->MODER &= ~(3u << (12 * 2));
    GPIOD->MODER |=  (1u << (12 * 2));         /* PD12 = output */

    for (int i = 0; i < 6; i++)                /* short green blink: bootloader is alive */
    {
        GPIOD->ODR ^= (1u << 12);
        delay(400000);
    }
    /* print BOOT on USART2 here (M1) */

    if (vector_table_valid(SLOT_A_VT, SLOT_A_START, SLOT_A_END)) 
    {
        GPIOD->ODR &= ~(1u << 12);             /* green off before leaving */
        jump_to_app(SLOT_A_VT);                /* never returns */
    }

    for (;;)                                   /* no valid app: stay here, blink green */
    {
        GPIOD->ODR ^= (1u << 12);
        delay(800000);
    }
}