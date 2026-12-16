
#include "bsp_lcd.h"
#include "bsp_lcd_ex.h"


#define FB_SIZE (BSP_LTDC_LAYER_LINE_IN_BYTES * BSP_LTDC_LAYER_HEIGHT)

__attribute__((section(".framebuffer"), aligned(32)))
uint8_t frameBuffer[FB_SIZE];


static void BSP_lcdFillRect(uint32_t rgb888, uint32_t x_start, uint32_t x_width, uint32_t y_start, uint32_t y_height);


/**
 * @brief  Returns the start address of the frame buffer.
 * @note   The buffer is placed in the external SDRAM by the linker script.
 *         The address is written to the layer's CFBAR register.
 * @retval Frame buffer address as a 32-bit value.
 */
uint32_t BSP_lcdGetFbAddress(void)
{
	return (uint32_t)frameBuffer;
}


/**
 * @brief  Fills the whole layer frame buffer with a single color (RGB888).
 * @param  rgb888  Color as 0xRRGGBB.
 * @note   Call it after the SDRAM is initialized and before the layer is
 *         enabled, so the first displayed frame is already filled.
 * @retval None
 */
void BSP_lcdSetFbBackgroundColor(uint32_t rgb888)
{
    BSP_lcdFillRect(rgb888, 0U, BSP_LTDC_LAYER_WIDTH, 0U, BSP_LTDC_LAYER_HEIGHT);
}


/**
 * @brief  Fills a rectangle in the layer frame buffer with a solid color (RGB888 only).
 * @param  rgb888   Color as 0xRRGGBB.
 * @param  x_start  X of the left edge in pixels, relative to the layer (0 = left).
 * @param  x_width  Width in pixels; clipped to the layer.
 * @param  y_start  Y of the top edge in pixels, relative to the layer (0 = top).
 * @param  y_height Height in pixels; clipped to the layer.
 * @retval None
 * @note   Pixels are stored in memory as B, G, R (3 bytes each) and written
 *         byte by byte, so there is no unaligned word access to the SDRAM.
 *         A rectangle that starts outside the layer is ignored.
 */
static void BSP_lcdFillRect(uint32_t rgb888, uint32_t x_start, uint32_t x_width,
                           uint32_t y_start, uint32_t y_height)
{
	/* Clip to the layer */
    if ((x_start >= BSP_LTDC_LAYER_WIDTH) || (y_start >= BSP_LTDC_LAYER_HEIGHT))
    {
        return;
    }
    if (x_width > (BSP_LTDC_LAYER_WIDTH - x_start))
    {
        x_width = BSP_LTDC_LAYER_WIDTH - x_start;
    }
    if (y_height > (BSP_LTDC_LAYER_HEIGHT - y_start))
    {
        y_height = BSP_LTDC_LAYER_HEIGHT - y_start;
    }

    /* Memory order for RGB888 is B, G, R */
    const uint8_t b = (uint8_t)(rgb888);
    const uint8_t g = (uint8_t)(rgb888 >> 8U);
    const uint8_t r = (uint8_t)(rgb888 >> 16U);

    for (uint32_t y = y_start; y < (y_start + y_height); y++)
    {
        uint8_t *p = &frameBuffer[(y * BSP_LTDC_LAYER_LINE_IN_BYTES) + (x_start * BSP_LCD_BPP)];

        for (uint32_t x = 0U; x < x_width; x++)
        {
            *p++ = b;
            *p++ = g;
            *p++ = r;
        }
    }
}


/**
 * @brief  Draws eight vertical color bars across the whole layer (RGB888 only).
 * @note   Order from left to right: white, yellow, cyan, green, magenta, red,
 *         blue, black. With a layer width of 200 pixels each bar is 25 pixels
 *         wide; if the width is not divisible by 8, the last bar takes the
 *         remainder. Call it after the SDRAM and LTDC are initialized and
 *         before the layer is enabled, so the first displayed frame is
 *         already correct.
 * @retval None
 */
void BSP_lcdTestDrawColor(void)
{
    static const uint32_t colors[8] =
    {
        0xFFFFFFU,  /* white   */
        0xFFFF00U,  /* yellow  */
        0x00FFFFU,  /* cyan    */
        0x00FF00U,  /* green   */
        0xFF00FFU,  /* magenta */
        0xFF0000U,  /* red     */
        0x0000FFU,  /* blue    */
        0x000000U   /* black   */
    };

    const uint32_t barW = BSP_LTDC_LAYER_WIDTH / 8U;

    for (uint32_t i = 0U; i < 8U; i++)
    {
        /* the last bar takes whatever width is left */
        uint32_t w = (i == 7U) ? (BSP_LTDC_LAYER_WIDTH - (i * barW)) : barW;

        BSP_lcdFillRect(colors[i], i * barW, w, 0U, BSP_LTDC_LAYER_HEIGHT);
    }
}
