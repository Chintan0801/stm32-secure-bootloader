#include "stm32f4xx.h"

static void delay(volatile uint32_t n) 
{
    while (n--) { } 
}

int speed = 5;
int buffer[100];

int main(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;       /* clock on for port D */
    GPIOD->MODER &= ~(3u << (12 * 2));
    GPIOD->MODER |=  (1u << (12 * 2));         /* PD12 = output */
    for (;;) {
        GPIOD->ODR ^= (1u << 12);              /* toggle green LED */
        delay(800000 + speed + buffer[0]);
    }
}