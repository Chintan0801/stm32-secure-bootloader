#include "stm32f407xx.h"
#include "memory_map.h"

typedef void (*entry_fn)(void);

int vector_table_valid(uint32_t vt, uint32_t slot_start, uint32_t slot_end)
{
    uint32_t sp = *(volatile uint32_t *)vt;
    uint32_t pc = *(volatile uint32_t *)(vt + 4);
    int sp_ok = (sp > SRAM_START) && (sp <= SRAM_END + 1);        /* stack top inside SRAM */
    int pc_ok = (pc & 1u) && (pc > vt) && (pc < slot_end);          /* Thumb bit, inside the slot */
    return sp_ok && pc_ok && (vt > slot_start);
}

void jump_to_app(uint32_t vt)
{
    uint32_t sp = *(volatile uint32_t *)vt;
    uint32_t pc = *(volatile uint32_t *)(vt + 4);

    __disable_irq();

    /* Stop SysTick and every interrupt the bootloader may have used */
    SysTick->CTRL = 0; SysTick->LOAD = 0; SysTick->VAL = 0;

    for (int i = 0; i < 8; i++) 
    {
        NVIC->ICER[i] = 0xFFFFFFFFu;   /* disable */
        NVIC->ICPR[i] = 0xFFFFFFFFu;   /* clear pending */
    }

    /* Put the bootloader's peripherals back to reset state */
    RCC->APB1RSTR |=  RCC_APB1RSTR_USART2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_USART2RST;
    RCC->APB1ENR  &= ~RCC_APB1ENR_USART2EN;

    SCB->VTOR = vt;                    /* app's vector table */
    __DSB(); __ISB();
    __set_MSP(sp);                     /* app's stack */
    __enable_irq();                    /* safe: NVIC and SysTick are off */
    ((entry_fn)pc)();                  /* never returns */
}