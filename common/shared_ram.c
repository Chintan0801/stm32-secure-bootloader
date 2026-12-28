#include "shared_ram.h"

__attribute__((section(".noinit"))) volatile shared_ram_t g_shared;