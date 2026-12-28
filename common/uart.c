#include "stm32f4xx.h"
#include "uart.h"

void uart_init(void)
{
    /* 1. Enable the clock for PORT A and USART2 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    /* 2. PA2, PA3 -> alternate function mode (2 bits per pin, value 0b10) */
    GPIOA->MODER &= ~((3u << (2 * 2)) | (3u << (3 * 2)));
    GPIOA->MODER |=  ((2u << (2 * 2)) | (2u << (3 * 2)));

    /* choose AF7 = USART2 (4 bits per pin in AFR[0], which covers pins 0-7) */
    GPIOA->AFR[0] &= ~((0xFu << (2 * 4)) | (0xFu << (3 * 4)));
    GPIOA->AFR[0] |=  ((7u << (2 * 4)) | (7u << (3 * 4)));

    /* 3. 115200 baud from 16 MHz: 16 000 000 / 115 200 = 138.9 -> 139 */
    USART2->BRR = 139;

    /* 4. transmitter + receiver + USART on (8N1 is the default) */
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void uart_putc(char c)
{
    while (!(USART2->SR & USART_SR_TXE)) 
    { 
        /* wait until the send register is empty */
    }  

    USART2->DR = (uint8_t)c;                  /* hand over the byte */
}

void uart_puts(const char *s)
{
    while (*s) \
    {
        if (*s == '\n') 
        {
            uart_putc('\r');      /* terminals need \r\n to start a new line */
        }

        uart_putc(*s++);
    }
}

int uart_getc_nonblocking(void)
{
    if (USART2->SR & USART_SR_RXNE)           /* a byte has arrived */
    {
        return (int)(USART2->DR & 0xFF);
    }

    return -1;
}

void uart_flush(void)
{
    while (!(USART2->SR & USART_SR_TC)) 
    { 
        /* TC = the last bit has left the pin */
    }   
}