#ifndef __ST7789_H
#define __ST7789_H

#include "all_head.h"
#include <stdint.h>

#include "st7789_font.h"

#define ST7789_WIDTH     240
#define ST7789_HEIGHT    240

#define ST7789_X_OFFSET  0
#define ST7789_Y_OFFSET  0

#define ST7789_SPI_TIMEOUT  100

extern SPI_HandleTypeDef hspi3;

/* ---- 基础绘制 ---- */
void ST7789_Init(void);
void ST7789_SetBacklight(uint8_t enable);
void ST7789_Fill(uint16_t color);
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *image);
void ST7789_SetRotation(uint8_t rotation);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
/* ---- 文字绘制 ---- */
/**
 * @brief 在指定位置绘制单个 ASCII 字符（8×16 点阵）
 * @param x, y      左上角坐标
 * @param ch        ASCII 字符 (0x20 ~ 0x7E)
 * @param fg_color  前景色（字符颜色），RGB565
 * @param bg_color  背景色，RGB565；透明背景时传入与 fg_color 相同值无意义，
 *                  建议使用 ST7789_DrawChar_Transparent 替代
 */
void ST7789_DrawChar(uint16_t x, uint16_t y, char ch,
                     uint16_t fg_color, uint16_t bg_color);

/**
 * @brief 在指定位置绘制单个字符，背景透明（仅写前景像素）
 */
void ST7789_DrawChar_Transparent(uint16_t x, uint16_t y, char ch, uint16_t fg_color);

/**
 * @brief 绘制字符串（自动换行不支持，遇到 '\0' 停止）
 * @param x, y      起始坐标
 * @param str       以 '\0' 结尾的 ASCII 字符串
 * @param fg_color  前景色
 * @param bg_color  背景色
 */
void ST7789_DrawString(uint16_t x, uint16_t y, const char *str,
                       uint16_t fg_color, uint16_t bg_color);

/**
 * @brief 绘制字符串，背景透明
 */
void ST7789_DrawString_Transparent(uint16_t x, uint16_t y, const char *str,
                                   uint16_t fg_color);

/**
 * @brief 绘制带缩放倍数的字符（整数倍放大，eg. scale=2 → 16×32）
 * @param scale     放大倍数，建议 1~4
 */
void ST7789_DrawChar_Scaled(uint16_t x, uint16_t y, char ch,
                            uint16_t fg_color, uint16_t bg_color, uint8_t scale);

/**
 * @brief 绘制带缩放倍数的字符串
 */
void ST7789_DrawString_Scaled(uint16_t x, uint16_t y, const char *str,
                               uint16_t fg_color, uint16_t bg_color, uint8_t scale);

void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

/* ---- 颜色常量（RGB565）---- */
#define ST7789_BLACK    0x0000
#define ST7789_WHITE    0xFFFF
#define ST7789_RED      0xF800
#define ST7789_GREEN    0x07E0
#define ST7789_BLUE     0x001F
#define ST7789_YELLOW   0xFFE0
#define ST7789_CYAN     0x07FF
#define ST7789_MAGENTA  0xF81F

#endif /* __ST7789_H */
