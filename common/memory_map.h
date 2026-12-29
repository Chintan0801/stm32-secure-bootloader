#pragma once

#define BOOT_START             0x08000000u
#define BOOT_SIZE              (32u * 1024u)
#define META1_START            0x08008000u     /* sector 2 */
#define META2_START            0x0800C000u     /* sector 3 */
#define META_SECTOR_SIZE       (16u * 1024u)
#define SLOT_A_START           0x08020000u     /* sectors 5-7 */
#define SLOT_B_START           0x08080000u     /* sectors 8-10 */
#define SLOT_SIZE              (384u * 1024u)
#define SLOT_A_END             (SLOT_A_START + SLOT_SIZE)
#define SLOT_B_END             (SLOT_B_START + SLOT_SIZE)
#define IMAGE_HEADER_SIZE      0x200u
#define SLOT_A_VT              (SLOT_A_START + IMAGE_HEADER_SIZE)   /* app vector table */
#define SLOT_B_VT              (SLOT_B_START + IMAGE_HEADER_SIZE)
#define SRAM_START             0x20000000u
#define SRAM_END               0x2001FFFFu
#define NOINIT_START           0x2001FF00u
#define FIRST_ERASABLE_SECTOR  2u
#define FLASH_LIMIT            0x08100000u     /* first address after the 1 MB of flash */