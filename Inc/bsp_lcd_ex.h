#ifndef BSP_LCD_EX_H
#define BSP_LCD_EX_H


/****************************************************************************
** Public define                                                           **
*****************************************************************************/
#define RGB888(r, g, b)  ((((uint32_t)(r) & 0xFFU) << 16U) | \
                          (((uint32_t)(g) & 0xFFU) <<  8U) | \
                          (((uint32_t)(b) & 0xFFU)))

#define VIOLET   RGB888(148,   0, 211)
#define INDIGO   RGB888( 75,   0, 130)
#define BLUE     RGB888(  0,   0, 255)
#define GREEN    RGB888(  0, 255,   0)
#define YELLOW   RGB888(255, 255,   0)
#define ORANGE   RGB888(255, 127,   0)
#define RED      RGB888(255,   0,   0)
#define WHITE    RGB888(255, 255, 255)

/****************************************************************************
** Public functions                                                        **
*****************************************************************************/
uint32_t BSP_lcdGetFbAddress         (void);
void     BSP_lcdTestDrawColor        (void);
void     BSP_lcdSetFbBackgroundColor (uint32_t rgb888);


#endif /* BSP_LCD_EX_H */
