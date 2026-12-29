#include  <string.h>
#include "stm32f4xx.h"
#include "memory.h"
#include "flash.h"
#include "memory_map.h"

#define FLASH_KEY1      0x45670123U
#define FLASH_KEY2      0xCDEF89ABU
#define FLASH_ERRS      (FLASH_SR_PGSERR | FLASH_SR_PGPERR | FLASH_SR_PGAERR | FLASH_SR_WRPERR)

/* Start address of each of the 12 sectors (RM0090, "Flash module organization") */
static const uint32_t s_sector_start[12] = {
    0x08000000u, 0x08004000u, 0x08008000u, 0x0800C000u,   /* 0-3: 16 KB  */
    0x08010000u,                                          /* 4:   64 KB  */
    0x08020000u, 0x08040000u, 0x08060000u, 0x08080000u,   /* 5-8: 128 KB */
    0x080A0000u, 0x080C0000u, 0x080E0000u                 /* 9-11 */
};

static void flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY) { }
}

static void flash_clear_errors(void)
{
    FLASH->SR = FLASH_ERRS | FLASH_SR_EOP;
}

static void flash_reset_data_cache(void)
{
    if (FLASH->ACR & FLASH_ACR_DCEN) 
    {
        FLASH->ACR &= ~FLASH_ACR_DCEN;
        FLASH->ACR |=  FLASH_ACR_DCRST;
        FLASH->ACR &= ~FLASH_ACR_DCRST;
        FLASH->ACR |=  FLASH_ACR_DCEN;
    }
}

void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) 
    {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
}

void flash_lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

int flash_sector_of(uint32_t addr)
{
    if (addr < s_sector_start[0] || addr >= FLASH_LIMIT)
        return -1;

    for (int s = 11; s >= 0; s--)
    {
        if (addr >= s_sector_start[s]) 
            return s;
    }

    return -1;
}

int flash_erase_sector(uint32_t sector)
{
    if (sector < FIRST_ERASABLE_SECTOR || sector > 11) 
        return -1;

    if (FLASH->CR & FLASH_CR_LOCK) 
        return -1;

    flash_wait();
    flash_clear_errors();

    FLASH->CR &= ~(FLASH_CR_PSIZE | FLASH_CR_SNB);
    FLASH->CR |= FLASH_CR_PSIZE_1 | FLASH_CR_SER | (sector << FLASH_CR_SNB_Pos);
    FLASH->CR |= FLASH_CR_STRT;

    flash_wait();

    FLASH->CR &= ~(FLASH_CR_SER | FLASH_CR_SNB);
    flash_reset_data_cache();

    return (FLASH->SR & FLASH_ERRS) ? -1 : 0;
}

int flash_program_word(uint32_t addr, uint32_t data)
{
    if ((addr & 3u) != 0) 
        return -1;
    if (addr < META1_START || addr + 4u > FLASH_LIMIT) 
        return -1;
    if (FLASH->CR & FLASH_CR_LOCK) 
        return -1;

    flash_wait();
    flash_clear_errors();

    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= FLASH_CR_PSIZE_1 | FLASH_CR_PG;

    *(volatile uint32_t *)addr = data;

    flash_wait();
    FLASH->CR &= ~FLASH_CR_PG;

    if (FLASH->SR & FLASH_ERRS) 
        return -1;

    return (*(volatile uint32_t *)addr == data) ? 0 : -1;
}

int flash_write(uint32_t addr, const uint8_t *data, size_t len)
{
    if ((len & 3u) != 0) 
        return -1;

    for (size_t i = 0; i < len; i += 4) 
    {
        uint32_t word;
        memcpy(&word, data + i, 4);

        if (flash_program_word(addr + (uint32_t)i, word) != 0) 
            return -1;
    }
    
    return 0;
}