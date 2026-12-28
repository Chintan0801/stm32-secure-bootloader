#pragma once
#include <stdint.h>

#define SHARED_MAGIC      0xB007DA7Au   /* "this note is real" */
#define REQ_NONE          0u
#define REQ_ENTER_UPDATE  1u

typedef struct {
    uint32_t magic;        /* must equal SHARED_MAGIC, or the rest is garbage */
    uint32_t request;      /* what the app wants */
    uint32_t boot_slot;    /* bootloader tells the app which slot it runs from (later) */
    uint32_t reset_cause;  /* bootloader tells the app why the chip reset */
} shared_ram_t;

extern volatile shared_ram_t g_shared;