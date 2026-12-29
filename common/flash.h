#pragma once
#include <stdint.h>
#include <stddef.h>

void flash_unlock(void);
void flash_lock(void);
int  flash_sector_of(uint32_t addr);                  /* sector number 0-11, or -1 */
int  flash_erase_sector(uint32_t sector);             /* 0 = OK, -1 = refused or failed */
int  flash_program_word(uint32_t addr, uint32_t data);
int  flash_write(uint32_t addr, const uint8_t *data, size_t len);