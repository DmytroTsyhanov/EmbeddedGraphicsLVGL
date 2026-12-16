#ifndef BSP_LCD_H
#define BSP_LCD_H

#include "stm32f746xx.h"
#include "board.h"

#define BSP_LCD_WIDTH  (480U)
#define BSP_LCD_HEIGHT (272U)

#define LANDSCAPE 0  //Горизонтальная / альбомная
#define PORTRAIT  1  //Портрет
#define BSP_LCD_ORIENTATION LANDSCAPE

#if (BSP_LCD_ORIENTATION == LANDSCAPE)
     #define BSP_LCD_ACTIVE_WIDTH  BSP_LCD_WIDTH
     #define BSP_LCD_ACTIVE_HEIGHT BSP_LCD_HEIGHT
#elif (BSP_LCD_ORIENTATION == PORTRAIT)
     #define BSP_LCD_ACTIVE_WIDTH  BSP_LCD_HEIGHT
     #define BSP_LCD_ACTIVE_HEIGHT BSP_LCD_WIDTH
#endif

#define BSP_LCD_PIXEL_FMT_RGB888 1U
#define BSP_LCD_PIXEL_FMT        BSP_LCD_PIXEL_FMT_RGB888
#define BSP_LCD_BPP              3U


//Layer param
#define BSP_LTDC_LAYER_H_START       (0U)
#define BSP_LTDC_LAYER_H_STOP        (BSP_LTDC_LAYER_H_START + BSP_LCD_WIDTH)
#define BSP_LTDC_LAYER_V_START       (0U)
#define BSP_LTDC_LAYER_V_STOP        (BSP_LTDC_LAYER_V_START + BSP_LCD_HEIGHT)
#define BSP_LTDC_LAYER_WIDTH         (BSP_LTDC_LAYER_H_STOP - BSP_LTDC_LAYER_H_START)
#define BSP_LTDC_LAYER_HEIGHT        (BSP_LTDC_LAYER_V_STOP - BSP_LTDC_LAYER_V_START)
#define BSP_LTDC_LAYER_LINE_IN_BYTES (BSP_LTDC_LAYER_WIDTH * BSP_LCD_BPP)

#define BSP_HSW 1
#define BSP_HBP 43
#define BSP_HFP 8

#define BSP_VSW 10
#define BSP_VBP 12
#define BSP_VFP 4


/****************************************************************************
** Public GPIO mapping                                                     **
*****************************************************************************/
extern GPIO_TypeDef * const ltdcIoPorts[];
extern const uint8_t ltdcPins[];


/****************************************************************************
** Public variables                                                        **
*****************************************************************************/
extern const uint8_t totalLtdcPins;


/****************************************************************************
** Public functions                                                        **
*****************************************************************************/
void BSP_lcdInit (void);


#endif /* BSP_LCD_H */
