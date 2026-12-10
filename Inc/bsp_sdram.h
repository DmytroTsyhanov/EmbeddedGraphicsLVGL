#ifndef BSP_SDRAM_H
#define BSP_SDRAM_H

#include <stdint.h>

#define BSP_SDRAM_BASE  0xC0000000UL   /* FMC SDRAM bank 1                  */
#define BSP_SDRAM_SIZE  0x00800000UL   /* 8 MB usable (16-bit data bus)     */

/* Call after SystemClockSetup(): FMC timings assume HCLK = 216 MHz */
void     BSP_sdramInit(void);

/* Write/read-back test from BSP_SDRAM_BASE.
 * Returns 0 on success, otherwise the address of the first failing word. */
uint32_t BSP_sdramTest(uint32_t sizeBytes);

#endif /* BSP_SDRAM_H */
