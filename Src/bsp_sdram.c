#include "bsp_sdram.h"
#include "stm32f746xx.h"

/*
 * STM32F746G-DISCO: 128-Mbit SDRAM (MT48LC4M32B2B5-7 per the ST BSP), 16-bit bus wired,
 * 8 MB usable, FMC SDRAM bank 1 (SDNE0 = PH3, SDCKE0 = PC3) at 0xC0000000.
 * SDCLK = HCLK / 2 = 108 MHz, CAS latency 2.
 */

/* ---- FMC_SDCR1 ---- */
#define SDRAM_SDCR_VALUE   ( (0UL << 0U)   /* NC    : 8 column bits          */ \
                           | (1UL << 2U)   /* NR    : 12 row bits            */ \
                           | (1UL << 4U)   /* MWID  : 16-bit data bus        */ \
                           | (1UL << 6U)   /* NB    : 4 internal banks       */ \
                           | (2UL << 7U)   /* CAS   : 2 cycles               */ \
                           | (0UL << 9U)   /* WP    : write access allowed   */ \
                           | (2UL << 10U)  /* SDCLK : 2 x HCLK period        */ \
                           | (1UL << 12U)  /* RBURST: read burst enabled     */ \
                           | (0UL << 13U)) /* RPIPE : no read pipe delay     */

/* ---- FMC_SDTR1 (each field = clock cycles - 1) ---- */
#define SDRAM_SDTR_VALUE   ( ((2UL - 1UL) << 0U)   /* TMRD: load mode to active  */ \
                           | ((7UL - 1UL) << 4U)   /* TXSR: exit self refresh    */ \
                           | ((4UL - 1UL) << 8U)   /* TRAS: self refresh time    */ \
                           | ((7UL - 1UL) << 12U)  /* TRC : row cycle            */ \
                           | ((2UL - 1UL) << 16U)  /* TWR : write recovery       */ \
                           | ((2UL - 1UL) << 20U)  /* TRP : row precharge        */ \
                           | ((2UL - 1UL) << 24U)) /* TRCD: row to column        */

/* ---- FMC_SDCMR ---- */
#define SDCMR_MODE_CLK_EN    1UL
#define SDCMR_MODE_PALL      2UL
#define SDCMR_MODE_AREF      3UL
#define SDCMR_MODE_LOADMODE  4UL
#define SDCMR_CTB1           (1UL << 4U)    /* target: bank 1               */
#define SDCMR_NRFS_Pos       5U             /* number of auto refresh - 1   */
#define SDCMR_MRD_Pos        9U             /* mode register definition     */

#define SDSR_BUSY            (1UL << 5U)

/* Mode register: burst length 1, sequential, CAS 2, standard, single write */
#define SDRAM_MODE_REG       0x0220UL

/* Refresh timer: COUNT field starts at bit 1 */
#define SDRAM_REFRESH_COUNT  0x0603UL


typedef struct
{
    GPIO_TypeDef *port;
    uint8_t       pin;
} sdramPin_t;

static const sdramPin_t sdramPins[] =
{
    /* PC3: SDCKE0 */
    {GPIOC, 3},

    /* PD: D2 D3 D13 D14 D15 D0 D1 */
    {GPIOD, 0}, {GPIOD, 1}, {GPIOD, 8}, {GPIOD, 9}, {GPIOD, 10},
    {GPIOD, 14}, {GPIOD, 15},

    /* PE: NBL0 NBL1 D4..D12 */
    {GPIOE, 0}, {GPIOE, 1}, {GPIOE, 7}, {GPIOE, 8}, {GPIOE, 9},
    {GPIOE, 10}, {GPIOE, 11}, {GPIOE, 12}, {GPIOE, 13}, {GPIOE, 14},
    {GPIOE, 15},

    /* PF: A0..A5, SDNRAS (PF11), A6..A9 */
    {GPIOF, 0}, {GPIOF, 1}, {GPIOF, 2}, {GPIOF, 3}, {GPIOF, 4},
    {GPIOF, 5}, {GPIOF, 11}, {GPIOF, 12}, {GPIOF, 13}, {GPIOF, 14},
    {GPIOF, 15},

    /* PG: A10 A11 BA0 BA1 SDCLK(PG8) SDNCAS(PG15) */
    {GPIOG, 0}, {GPIOG, 1}, {GPIOG, 4}, {GPIOG, 5}, {GPIOG, 8},
    {GPIOG, 15},

    /* PH: SDNE0 (PH3), SDNWE (PH5) */
    {GPIOH, 3}, {GPIOH, 5}
};

#define SDRAM_TOTAL_PINS  (sizeof(sdramPins) / sizeof(sdramPins[0]))


static void sdramDelay(volatile uint32_t n)
{
    while (n--) { }
}

static void sdramCmd(uint32_t cmd)
{
    while (FMC_Bank5_6->SDSR & SDSR_BUSY) { }
    FMC_Bank5_6->SDCMR = cmd;
    while (FMC_Bank5_6->SDSR & SDSR_BUSY) { }
}

static void sdramPinInit(void)
{
    /* GPIOC, GPIOD, GPIOE, GPIOF, GPIOG, GPIOH clocks */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN |
                    RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN |
                    RCC_AHB1ENR_GPIOGEN | RCC_AHB1ENR_GPIOHEN;
    (void)RCC->AHB1ENR;

    for (uint32_t i = 0U; i < SDRAM_TOTAL_PINS; i++)
    {
        GPIO_TypeDef *port = sdramPins[i].port;
        uint32_t pin   = sdramPins[i].pin;
        uint32_t pos   = pin * 2U;
        uint32_t afIdx = pin >> 3U;
        uint32_t afPos = (pin & 7U) * 4U;

        /* AF12 = FMC */
        port->AFR[afIdx] = (port->AFR[afIdx] & ~(0x0FUL << afPos)) | (12UL << afPos);

        /* Same as the ST BSP: push-pull, high speed (10), pull-up (01) */
        port->OTYPER  &= ~(1UL << pin);
        port->OSPEEDR = (port->OSPEEDR & ~(3UL << pos)) | (2UL << pos);
        port->PUPDR   = (port->PUPDR   & ~(3UL << pos)) | (1UL << pos);

        /* Alternate function mode (last, so the pin never glitches as GPIO) */
        port->MODER = (port->MODER & ~(3UL << pos)) | (2UL << pos);
    }
}

void BSP_sdramInit(void)
{
    sdramPinInit();

    /* Enable the FMC clock */
    RCC->AHB3ENR |= RCC_AHB3ENR_FMCEN;
    (void)RCC->AHB3ENR;

    /* Control and timing registers (bank 1) */
    FMC_Bank5_6->SDCR[0] = SDRAM_SDCR_VALUE;
    FMC_Bank5_6->SDTR[0] = SDRAM_SDTR_VALUE;

    /* 1. Provide the clock to the SDRAM */
    sdramCmd(SDCMR_MODE_CLK_EN | SDCMR_CTB1);

    /* 2. Wait at least 100 us (generous, ~ms at 216 MHz) */
    sdramDelay(200000U);

    /* 3. Precharge all banks */
    sdramCmd(SDCMR_MODE_PALL | SDCMR_CTB1);

    /* 4. Eight auto-refresh cycles */
    sdramCmd(SDCMR_MODE_AREF | SDCMR_CTB1 | ((8UL - 1UL) << SDCMR_NRFS_Pos));

    /* 5. Program the SDRAM mode register */
    sdramCmd(SDCMR_MODE_LOADMODE | SDCMR_CTB1 | (SDRAM_MODE_REG << SDCMR_MRD_Pos));

    /* 6. Refresh rate */
    FMC_Bank5_6->SDRTR = (SDRAM_REFRESH_COUNT << 1U);
}

uint32_t BSP_sdramTest(uint32_t sizeBytes)
{
    volatile uint32_t *mem = (volatile uint32_t *)BSP_SDRAM_BASE;
    uint32_t words = sizeBytes / 4U;
    const uint32_t mask = 0xA5A5A5A5U;
    uint32_t i;

    /* Pass 1: address-dependent pattern (catches address line faults) */
    for (i = 0U; i < words; i++)
    {
        mem[i] = i ^ mask;
    }
    for (i = 0U; i < words; i++)
    {
        if (mem[i] != (i ^ mask))
        {
            return (uint32_t)BSP_SDRAM_BASE + (i * 4U);
        }
    }

    /* Pass 2: inverted pattern (catches stuck data bits) */
    for (i = 0U; i < words; i++)
    {
        mem[i] = (uint32_t)(~(i ^ mask));
    }
    for (i = 0U; i < words; i++)
    {
        if (mem[i] != (uint32_t)(~(i ^ mask)))
        {
            return (uint32_t)BSP_SDRAM_BASE + (i * 4U);
        }
    }

    return 0U;
}
