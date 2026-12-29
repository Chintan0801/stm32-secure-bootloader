#include "stm32f4xx.h"
#include "memory_map.h"
#include "shared_ram.h"
#include "uart.h"
#include "log.h"

int  vector_table_valid(uint32_t vt, uint32_t slot_start, uint32_t slot_end);
void jump_to_app(uint32_t vt);

void flash_test_command(char c);

/* Reset causes (bit flags, so several can be set at once) */
#define RESET_POR   (1u << 0)   /* power-on */
#define RESET_PIN   (1u << 1)   /* reset pin / black button */
#define RESET_SW    (1u << 2)   /* software: NVIC_SystemReset() */
#define RESET_IWDG  (1u << 3)   /* independent watchdog */

/* What the bootloader decided */
#define DECIDE_BOOT_APP     0u
#define DECIDE_APP_REQUEST  1u
#define DECIDE_BUTTON       2u
#define DECIDE_NO_IMAGE     3u

/* Globals so you can read them in GDB (until UART logging exists) */
volatile uint32_t g_reset_cause;
volatile uint32_t g_decision;

static void delay(volatile uint32_t n) { while (n--) { } }

static void leds_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    GPIOD->MODER &= ~((3u << (12 * 2)) | (3u << (13 * 2)) | (3u << (14 * 2)));
    GPIOD->MODER |=  ((1u << (12 * 2)) | (1u << (13 * 2)) | (1u << (14 * 2)));   /* PD12 green, PD13 orange = outputs */
}

static uint32_t read_reset_cause(void)
{
    uint32_t csr = RCC->CSR;
    uint32_t cause = 0;

    if (csr & RCC_CSR_PORRSTF)  cause |= RESET_POR;
    if (csr & RCC_CSR_PINRSTF)  cause |= RESET_PIN;
    if (csr & RCC_CSR_SFTRSTF)  cause |= RESET_SW;
    if (csr & RCC_CSR_IWDGRSTF) cause |= RESET_IWDG;

    RCC->CSR |= RCC_CSR_RMVF;    /* clear all flags so the next reset starts fresh */
    
    return cause;
}

static void log_reset_cause(uint32_t c)
{
    log_printf("boot: reset cause:%s%s%s%s\n",
               (c & RESET_POR)  ? " POR"  : "",
               (c & RESET_PIN)  ? " PIN"  : "",
               (c & RESET_SW)   ? " SW"   : "",
               (c & RESET_IWDG) ? " IWDG" : "");
}

static const char *decision_name(uint32_t d)
{
    switch (d) 
    {
    case DECIDE_BOOT_APP:    
        return "BOOT_APP";
    case DECIDE_APP_REQUEST: 
        return "APP_REQUEST";
    case DECIDE_BUTTON:      
        return "BUTTON";
    default:
        return "NO_IMAGE";
    }
}

static int button_held(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;   /* PA0 is an input after reset */
    delay(1000);                           /* let the pin settle */

    int pressed = 0;

    for (int i = 0; i < 10; i++) 
    {
        if (GPIOA->IDR & 1u) pressed++;    /* bit 0 = PA0, 1 = pressed */
        delay(10000);
    }

    return pressed >= 8;                   /* mostly pressed = really held */
}

// static void update_mode(void)
// {
//     log_printf("boot: update mode, waiting for host\n");
//     for (;;)                               /* M6 will receive firmware here */
//     {                             
//         GPIOD->ODR ^= (1u << 13);          /* fast orange blink */
//         delay(200000);
//     }
// }

static void update_mode(void)
{
    log_printf("boot: update mode, waiting for host\n");
    flash_test_command('?');                     /* prints the key list */
    for (;;) {
        GPIOD->ODR ^= (1u << 13);                /* orange blink */
        for (int i = 0; i < 20; i++) {           /* check for a key every few ms */
            delay(10000);
            int c = uart_getc_nonblocking();
            if (c > 0) flash_test_command((char)c);
        }
    }
}

int main(void)
{
    leds_init();
    uart_init();
    g_reset_cause = read_reset_cause();

    log_printf("\nBOOT: STM32F407 bootloader v0.3\n");
    log_reset_cause(g_reset_cause);

    int app_ok = vector_table_valid(SLOT_A_VT, SLOT_A_START, SLOT_A_END);
    log_printf("boot: slot A %s\n", app_ok ? "valid" : "empty or invalid");

    /* The decision, in priority order */
    if (g_shared.magic == SHARED_MAGIC && g_shared.request == REQ_ENTER_UPDATE) 
    {
        g_shared.request = REQ_NONE;       /* act on the note only once */
        g_decision = DECIDE_APP_REQUEST;
    } 
    else if (button_held()) 
    {
        g_decision = DECIDE_BUTTON;
    } 
    else if (!app_ok) 
    {
        g_decision = DECIDE_NO_IMAGE;
    } 
    else 
    {
        g_decision = DECIDE_BOOT_APP;
    }
    log_printf("boot: decision = %s\n", decision_name(g_decision));

    for (int i = 0; i < 6; i++)         /* 3 green blinks: "bootloader alive" */
    {          
        GPIOD->ODR ^= (1u << 12);
        delay(400000);
    }

    if (g_decision == DECIDE_BOOT_APP) 
    {
        g_shared.magic = SHARED_MAGIC;     /* leave info for the app */
        g_shared.request = REQ_NONE;
        g_shared.boot_slot = 0;            /* 0 = Slot A */
        g_shared.reset_cause = g_reset_cause;

        log_printf("boot: jumping to app at 0x%08lx\n", (unsigned long)SLOT_A_VT);
        uart_flush();

        GPIOD->ODR &= ~(1u << 12);
        jump_to_app(SLOT_A_VT);            /* never returns */
    }

    update_mode();                         /* every other decision ends here */
}