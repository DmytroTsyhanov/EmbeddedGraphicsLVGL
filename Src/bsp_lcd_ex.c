
#include "bsp_lcd.h"
#include "bsp_lcd_ex.h"


#if BSP_LCD_PIXEL_FMT == BSP_LCD_PIXEL_FMT_RGB565
	#define FB_SIZE (BSP_LCD_WIDTH * BSP_LCD_HEIGHT * 2)
#elif BSP_LCD_PIXEL_FMT == BSP_LCD_PIXEL_FMT_RGB666
	#define FB_SIZE ((BSP_LCD_WIDTH * BSP_LCD_HEIGHT * 2) + ((BSP_LCD_WIDTH * BSP_LCD_HEIGHT *2)/8U)+1U)
#elif BSP_LCD_PIXEL_FMT == BSP_LCD_PIXEL_FMT_RGB888
	#define FB_SIZE (BSP_LCD_WIDTH * BSP_LCD_HEIGHT * 3)
#else
	#error"Select pixel format"
#endif

#if (BSP_LCD_PIXEL_FMT != BSP_LCD_PIXEL_FMT_RGB888)
  #error "bsp_lcd_fill_rect() supports RGB888 only"
#endif

__attribute__((section(".framebuffer"), aligned(32)))
uint8_t frameBuffer[FB_SIZE];


static void BSP_lcdFillRect     (uint32_t rgb888, uint32_t x_start, uint32_t x_width, uint32_t y_start, uint32_t y_height);
static void BSP_writeToFbRgb888 (uint32_t rgb888);


uint32_t BSP_lcdGetFbAddress(void)
{
	return (uint32_t)frameBuffer;
}


void BSP_writeToFbRgb888(uint32_t rgb888)
{
	//TODO
}


void BSP_lcdSetFbBackgroundColor(uint32_t rgb888)
{
#if(BSP_LCD_PIXEL_FMT == BSP_LCD_PIXEL_FMT_RGB565)
	write_to_fb_rgb565((uint16_t*)bsp_fb,(FB_SIZE/2U),Convert_RGB888_to_RGB565(rgb888));
#elif(BSP_LCD_PIXEL_FMT == BSP_LCD_PIXEL_FMT_RGB666)
	write_to_fb_rgb666(Convert_RGB888_to_RGB666(rgb888));
#elif(BSP_LCD_PIXEL_FMT == BSP_LCD_PIXEL_FMT_RGB888)
	BSP_writeToFbRgb888(rgb888);
#else
	#error"Select pixel format"
#endif
}


/**
 * @brief  Fills a rectangle in the frame buffer with a solid color (RGB888 only).
 * @param  rgb888   Color as 0xRRGGBB.
 * @param  x_start  X of the left edge in pixels (0 = left).
 * @param  x_width  Width in pixels; clipped to the screen.
 * @param  y_start  Y of the top edge in pixels (0 = top).
 * @param  y_height Height in pixels; clipped to the screen.
 * @retval None
 * @note   Pixels are stored in memory as B, G, R (3 bytes each) and written
 *         byte by byte, so there is no unaligned word access to the SDRAM.
 *         A rectangle that starts outside the screen is ignored.
 */
static void BSP_lcdFillRect(uint32_t rgb888, uint32_t x_start, uint32_t x_width,
                            uint32_t y_start, uint32_t y_height)
{
    /* Clip to the screen */
    if ((x_start >= BSP_LCD_ACTIVE_WIDTH) || (y_start >= BSP_LCD_ACTIVE_HEIGHT))
    {
        return;
    }
    if (x_width > (BSP_LCD_ACTIVE_WIDTH - x_start))
    {
        x_width = BSP_LCD_ACTIVE_WIDTH - x_start;
    }
    if (y_height > (BSP_LCD_ACTIVE_HEIGHT - y_start))
    {
        y_height = BSP_LCD_ACTIVE_HEIGHT - y_start;
    }

    /* Memory order for RGB888 is B, G, R */
    const uint8_t b = (uint8_t)(rgb888);
    const uint8_t g = (uint8_t)(rgb888 >> 8U);
    const uint8_t r = (uint8_t)(rgb888 >> 16U);

    for (uint32_t y = y_start; y < (y_start + y_height); y++)
    {
        uint8_t *p = &frameBuffer[(y * BSP_LCD_LINE_BYTES) + (x_start * BSP_LCD_BPP)];

        for (uint32_t x = 0U; x < x_width; x++)
        {
            *p++ = b;
            *p++ = g;
            *p++ = r;
        }
    }
}


/**
 * @brief  Draws eight vertical color bars across the whole screen (RGB888 only).
 * @note   Order from left to right: white, yellow, cyan, green, magenta, red,
 *         blue, black. With a width of 480 pixels each bar is 60 pixels wide;
 *         if the width is not divisible by 8, the last bar takes the remainder.
 *         Call it after the SDRAM and LTDC are initialized and before the
 *         layer is enabled, so the first displayed frame is already correct.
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

    const uint32_t barW = BSP_LCD_ACTIVE_WIDTH / 8U;

    for (uint32_t i = 0U; i < 8U; i++)
    {
        /* the last bar takes whatever width is left */
        uint32_t w = (i == 7U) ? (BSP_LCD_ACTIVE_WIDTH - (i * barW)) : barW;

        BSP_lcdFillRect(colors[i], i * barW, w, 0U, BSP_LCD_ACTIVE_HEIGHT);
    }
}
