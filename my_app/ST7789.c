#include "st7789.h"

/* ST7789 命令 */
#define ST7789_NOP       0x00
#define ST7789_SWRESET   0x01
#define ST7789_SLPOUT    0x11
#define ST7789_NORON     0x13
#define ST7789_INVOFF    0x20
#define ST7789_INVON     0x21
#define ST7789_DISPON    0x29
#define ST7789_CASET     0x2A
#define ST7789_RASET     0x2B
#define ST7789_RAMWR     0x2C
#define ST7789_MADCTL    0x36
#define ST7789_COLMOD    0x3A

#define ST7789_PORCTRL   0xB2
#define ST7789_GCTRL     0xB7
#define ST7789_VCOMS     0xBB
#define ST7789_LCMCTRL   0xC0
#define ST7789_VDVVRHEN  0xC2
#define ST7789_VRHS      0xC3
#define ST7789_VDVS      0xC4
#define ST7789_FRCTRL2   0xC6
#define ST7789_PWCTRL1   0xD0
#define ST7789_PVGAMCTRL 0xE0
#define ST7789_NVGAMCTRL 0xE1

#define ST7789_CS_LOW()    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET)
#define ST7789_CS_HIGH()   HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET)

#define ST7789_DC_CMD()    HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET)
#define ST7789_DC_DATA()   HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET)

#define ST7789_BL_ON()     HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_SET)
#define ST7789_BL_OFF()    HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_RESET)

/*
 * DMA 状态：
 * 0 = 发送中
 * 1 = 完成
 * 2 = 错误
 */
static volatile uint8_t st7789_dma_done = 1;

/* DMA 阻塞等待封装：底层用 DMA，函数等待 DMA 完成后返回 */
static HAL_StatusTypeDef ST7789_SPI_Transmit_DMA_Blocking(uint8_t *data, uint16_t size)
{
    uint32_t tickstart;

    if (size == 0)
        return HAL_OK;

    st7789_dma_done = 0;

    if (HAL_SPI_Transmit_DMA(&hspi3, data, size) != HAL_OK)
    {
        st7789_dma_done = 2;
        return HAL_ERROR;
    }

    tickstart = HAL_GetTick();

    while (st7789_dma_done == 0)
    {
        if ((HAL_GetTick() - tickstart) > 1000)
        {
            HAL_SPI_Abort(&hspi3);
            st7789_dma_done = 2;
            return HAL_TIMEOUT;
        }
    }

    if (st7789_dma_done == 2)
        return HAL_ERROR;

    return HAL_OK;
}

/* 命令仍然用普通 SPI 发送 */
static void ST7789_WriteCommand(uint8_t cmd)
{
    ST7789_DC_CMD();
    ST7789_CS_LOW();
    HAL_SPI_Transmit(&hspi3, &cmd, 1, ST7789_SPI_TIMEOUT);
    ST7789_CS_HIGH();
}

/* 大块数据使用 DMA 发送 */
static void ST7789_WriteDataBuffer_DMA(uint8_t *data, uint16_t size)
{
    ST7789_DC_DATA();
    ST7789_CS_LOW();
    ST7789_SPI_Transmit_DMA_Blocking(data, size);
    ST7789_CS_HIGH();
}

static void ST7789_WriteCommandWithData(uint8_t cmd, const uint8_t *data, uint8_t len)
{
    ST7789_WriteCommand(cmd);

    if (len > 0)
    {
        ST7789_DC_DATA();
        ST7789_CS_LOW();
        HAL_SPI_Transmit(&hspi3, (uint8_t *)data, len, ST7789_SPI_TIMEOUT);
        ST7789_CS_HIGH();
    }
}

static void ST7789_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t data[4];

    x0 += ST7789_X_OFFSET;
    x1 += ST7789_X_OFFSET;
    y0 += ST7789_Y_OFFSET;
    y1 += ST7789_Y_OFFSET;

    data[0] = x0 >> 8;
    data[1] = x0 & 0xFF;
    data[2] = x1 >> 8;
    data[3] = x1 & 0xFF;
    ST7789_WriteCommandWithData(ST7789_CASET, data, 4);

    data[0] = y0 >> 8;
    data[1] = y0 & 0xFF;
    data[2] = y1 >> 8;
    data[3] = y1 & 0xFF;
    ST7789_WriteCommandWithData(ST7789_RASET, data, 4);

    ST7789_WriteCommand(ST7789_RAMWR);
}

void ST7789_SetBacklight(uint8_t enable)
{
    if (enable)
        ST7789_BL_ON();
    else
        ST7789_BL_OFF();
}

void ST7789_SetRotation(uint8_t rotation)
{
    uint8_t madctl = 0x00;

    switch (rotation % 4)
    {
        case 0:
            madctl = 0x00;
            break;

        case 1:
            madctl = 0x60;
            break;

        case 2:
            madctl = 0xC0;
            break;

        case 3:
            madctl = 0xA0;
            break;
    }

    /*
     * 如果红蓝反了，可以打开这一句：
     * madctl |= 0x08;
     */

    ST7789_WriteCommandWithData(ST7789_MADCTL, &madctl, 1);
}

void ST7789_Init(void)
{
    uint8_t data[16];

    ST7789_CS_HIGH();
    ST7789_DC_DATA();
    ST7789_BL_OFF();

    HAL_Delay(50);

    ST7789_WriteCommand(ST7789_SWRESET);
    HAL_Delay(150);

    ST7789_WriteCommand(ST7789_SLPOUT);
    HAL_Delay(120);

    data[0] = 0x55;   /* RGB565 */
    ST7789_WriteCommandWithData(ST7789_COLMOD, data, 1);
    HAL_Delay(10);

    data[0] = 0x00;
    ST7789_WriteCommandWithData(ST7789_MADCTL, data, 1);

    data[0] = 0x0C;
    data[1] = 0x0C;
    data[2] = 0x00;
    data[3] = 0x33;
    data[4] = 0x33;
    ST7789_WriteCommandWithData(ST7789_PORCTRL, data, 5);

    data[0] = 0x35;
    ST7789_WriteCommandWithData(ST7789_GCTRL, data, 1);

    data[0] = 0x19;
    ST7789_WriteCommandWithData(ST7789_VCOMS, data, 1);

    data[0] = 0x2C;
    ST7789_WriteCommandWithData(ST7789_LCMCTRL, data, 1);

    data[0] = 0x01;
    ST7789_WriteCommandWithData(ST7789_VDVVRHEN, data, 1);

    data[0] = 0x12;
    ST7789_WriteCommandWithData(ST7789_VRHS, data, 1);

    data[0] = 0x20;
    ST7789_WriteCommandWithData(ST7789_VDVS, data, 1);

    data[0] = 0x0F;
    ST7789_WriteCommandWithData(ST7789_FRCTRL2, data, 1);

    data[0] = 0xA4;
    data[1] = 0xA1;
    ST7789_WriteCommandWithData(ST7789_PWCTRL1, data, 2);

    {
        uint8_t gamma[] = {
            0xD0, 0x04, 0x0D, 0x11,
            0x13, 0x2B, 0x3F, 0x54,
            0x4C, 0x18, 0x0D, 0x0B,
            0x1F, 0x23
        };
        ST7789_WriteCommandWithData(ST7789_PVGAMCTRL, gamma, sizeof(gamma));
    }

    {
        uint8_t gamma[] = {
            0xD0, 0x04, 0x0C, 0x11,
            0x13, 0x2C, 0x3F, 0x44,
            0x51, 0x2F, 0x1F, 0x1F,
            0x20, 0x23
        };
        ST7789_WriteCommandWithData(ST7789_NVGAMCTRL, gamma, sizeof(gamma));
    }

    ST7789_WriteCommand(ST7789_INVON);

    ST7789_WriteCommand(ST7789_NORON);
    HAL_Delay(10);

    ST7789_WriteCommand(ST7789_DISPON);
    HAL_Delay(120);

    ST7789_SetRotation(0);

    ST7789_Fill(ST7789_BLACK);

    ST7789_BL_ON();
}

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    uint8_t data[2];

    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
        return;

    ST7789_SetAddressWindow(x, y, x, y);

    data[0] = color >> 8;
    data[1] = color & 0xFF;

    ST7789_WriteDataBuffer_DMA(data, 2);
}

void ST7789_Fill(uint16_t color)
{
    uint8_t data[1024];
    uint32_t pixels = ST7789_WIDTH * ST7789_HEIGHT;
    uint32_t i;

    uint8_t high = color >> 8;
    uint8_t low  = color & 0xFF;

    for (i = 0; i < sizeof(data); i += 2)
    {
        data[i]     = high;
        data[i + 1] = low;
    }

    ST7789_SetAddressWindow(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1);

    ST7789_DC_DATA();
    ST7789_CS_LOW();

    while (pixels > 0)
    {
        uint32_t chunk_pixels = pixels;

        if (chunk_pixels > sizeof(data) / 2)
            chunk_pixels = sizeof(data) / 2;

        ST7789_SPI_Transmit_DMA_Blocking(data, chunk_pixels * 2);

        pixels -= chunk_pixels;
    }

    ST7789_CS_HIGH();
}

void ST7789_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *image)
{
    uint8_t data[1024];
    uint32_t pixels;
    uint32_t i;

    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
        return;

    if ((x + w) > ST7789_WIDTH)
        w = ST7789_WIDTH - x;

    if ((y + h) > ST7789_HEIGHT)
        h = ST7789_HEIGHT - y;

    pixels = w * h;

    ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    ST7789_DC_DATA();
    ST7789_CS_LOW();

    while (pixels > 0)
    {
        uint32_t chunk_pixels = pixels;

        if (chunk_pixels > sizeof(data) / 2)
            chunk_pixels = sizeof(data) / 2;

        for (i = 0; i < chunk_pixels; i++)
        {
            uint16_t color = *image++;

            data[i * 2]     = color >> 8;
            data[i * 2 + 1] = color & 0xFF;
        }

        ST7789_SPI_Transmit_DMA_Blocking(data, chunk_pixels * 2);

        pixels -= chunk_pixels;
    }

    ST7789_CS_HIGH();
}

/*
 * 注意：
 * 如果你的工程里已经有 HAL_SPI_TxCpltCallback，
 * 不要重复定义，把下面 SPI3 这一段合并进去。
 */
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI3)
    {
        st7789_dma_done = 1;
    }
}

/*
 * 注意：
 * 如果你的工程里已经有 HAL_SPI_ErrorCallback，
 * 不要重复定义，把下面 SPI3 这一段合并进去。
 */
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI3)
    {
        st7789_dma_done = 2;
    }
}

/**
 * @brief  用指定颜色填充一个矩形区域（DMA 快速填充）
 * @param  x, y : 起始坐标
 * @param  w, h : 矩形宽高
 * @param  color : RGB565 颜色
 */
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint8_t data[1024];
    uint32_t pixels = (uint32_t)w * h;
    uint32_t i;
    uint8_t high = color >> 8;
    uint8_t low  = color & 0xFF;

    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
        return;
    if (x + w > ST7789_WIDTH) w = ST7789_WIDTH - x;
    if (y + h > ST7789_HEIGHT) h = ST7789_HEIGHT - y;

    /* 填充发送缓冲 */
    for (i = 0; i < sizeof(data); i += 2) {
        data[i]     = high;
        data[i + 1] = low;
    }

    ST7789_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    ST7789_DC_DATA();
    ST7789_CS_LOW();

    while (pixels > 0) {
        uint32_t chunk = (pixels > sizeof(data) / 2) ? (sizeof(data) / 2) : pixels;
        ST7789_SPI_Transmit_DMA_Blocking(data, chunk * 2);
        pixels -= chunk;
    }

    ST7789_CS_HIGH();
}

/* ================================================================
 *  ASCII 字符 / 字符串绘制
 *  字体：8×16 点阵，定义于 st7789_font.h 中的 Font8x16[][]
 *  每个字节的 bit7 对应该行最左侧像素（MSB = 左）
 * ================================================================ */

/**
 * @brief 绘制单个 ASCII 字符，带背景色（整块 8×16 区域一次性刷新）
 *
 * 策略：
 *   将整个字符的 8×16=128 个像素打包进一个 256 字节缓冲区，
 *   然后通过一次 SetAddressWindow + DMA 写入，避免逐像素 SPI 开销。
 */
void ST7789_DrawChar(uint16_t x, uint16_t y, char ch,
                     uint16_t fg_color, uint16_t bg_color)
{
    /* 8×16 = 128 像素，每像素 2 字节 → 256 字节缓冲 */
    uint8_t buf[FONT8X16_WIDTH * FONT8X16_HEIGHT * 2];
    uint8_t idx;
    uint8_t row, col;
    uint8_t line;
    uint32_t buf_pos = 0;

    /* 越界检查 */
    if (x + FONT8X16_WIDTH  > ST7789_WIDTH)  return;
    if (y + FONT8X16_HEIGHT > ST7789_HEIGHT) return;

    /* 不可见字符用空格代替 */
    if (ch < 0x20 || ch > 0x7E)
        ch = ' ';

    idx = (uint8_t)ch - 0x20;   /* 查表下标 */

    for (row = 0; row < FONT8X16_HEIGHT; row++)
    {
        line = Font8x16[idx][row];   /* 该行 8 个像素的位图 */

        for (col = 0; col < FONT8X16_WIDTH; col++)
        {
            uint16_t color;

            /* bit7 → 最左列，逐位向右移 */
            if (line & (0x80u >> col))
                color = fg_color;
            else
                color = bg_color;

            buf[buf_pos++] = color >> 8;
            buf[buf_pos++] = color & 0xFF;
        }
    }

    ST7789_SetAddressWindow(x, y,
                            x + FONT8X16_WIDTH  - 1,
                            y + FONT8X16_HEIGHT - 1);
    ST7789_WriteDataBuffer_DMA(buf, sizeof(buf));
}

/**
 * @brief 绘制单个 ASCII 字符，背景透明（仅写前景像素，逐像素 DrawPixel）
 *
 * 注意：透明模式性能低于带背景色版本，字符较多时建议用带背景色版本。
 */
void ST7789_DrawChar_Transparent(uint16_t x, uint16_t y, char ch, uint16_t fg_color)
{
    uint8_t idx;
    uint8_t row, col;
    uint8_t line;

    if (x + FONT8X16_WIDTH  > ST7789_WIDTH)  return;
    if (y + FONT8X16_HEIGHT > ST7789_HEIGHT) return;

    if (ch < 0x20 || ch > 0x7E)
        return;   /* 透明模式下不可见字符直接跳过 */

    idx = (uint8_t)ch - 0x20;

    for (row = 0; row < FONT8X16_HEIGHT; row++)
    {
        line = Font8x16[idx][row];

        for (col = 0; col < FONT8X16_WIDTH; col++)
        {
            if (line & (0x80u >> col))
                ST7789_DrawPixel(x + col, y + row, fg_color);
        }
    }
}

/**
 * @brief 绘制 ASCII 字符串，带背景色
 *        超出屏幕右边界时停止，不自动换行。
 */
void ST7789_DrawString(uint16_t x, uint16_t y, const char *str,
                       uint16_t fg_color, uint16_t bg_color)
{
    uint16_t cx = x;

    if (str == (void *)0)
        return;

    while (*str)
    {
        if (cx + FONT8X16_WIDTH > ST7789_WIDTH)
            break;   /* 超出屏幕宽度，停止 */

        ST7789_DrawChar(cx, y, *str, fg_color, bg_color);
        cx += FONT8X16_WIDTH;
        str++;
    }
}

/**
 * @brief 绘制 ASCII 字符串，背景透明
 */
void ST7789_DrawString_Transparent(uint16_t x, uint16_t y, const char *str,
                                   uint16_t fg_color)
{
    uint16_t cx = x;

    if (str == (void *)0)
        return;

    while (*str)
    {
        if (cx + FONT8X16_WIDTH > ST7789_WIDTH)
            break;

        ST7789_DrawChar_Transparent(cx, y, *str, fg_color);
        cx += FONT8X16_WIDTH;
        str++;
    }
}

/**
 * @brief 绘制单个字符，支持整数倍缩放
 *        scale=1 等同于 ST7789_DrawChar；scale=2 输出 16×32；以此类推。
 *        使用局部缓冲区逐行打包 DMA，保持 SPI 效率。
 *
 * @param scale  放大倍数，有效范围 1~4（超过 4 时按 4 处理）
 */
void ST7789_DrawChar_Scaled(uint16_t x, uint16_t y, char ch,
                            uint16_t fg_color, uint16_t bg_color, uint8_t scale)
{
    /* 每行像素数 = 8 * scale，最多 scale=4 → 32 像素 × 2 字节 = 64 字节 */
    uint8_t row_buf[FONT8X16_WIDTH * 4 * 2];   /* 最大行缓冲 */
    uint8_t idx;
    uint8_t row, col;
    uint8_t sr;     /* 行重复计数 */
    uint8_t sc;     /* 列重复计数 */
    uint8_t line;
    uint16_t char_w, char_h;
    uint32_t pos;

    if (scale == 0) scale = 1;
    if (scale > 4)  scale = 4;

    char_w = FONT8X16_WIDTH  * scale;
    char_h = FONT8X16_HEIGHT * scale;

    if (x + char_w > ST7789_WIDTH)  return;
    if (y + char_h > ST7789_HEIGHT) return;

    if (ch < 0x20 || ch > 0x7E)
        ch = ' ';

    idx = (uint8_t)ch - 0x20;

    ST7789_SetAddressWindow(x, y, x + char_w - 1, y + char_h - 1);

    ST7789_DC_DATA();
    ST7789_CS_LOW();

    for (row = 0; row < FONT8X16_HEIGHT; row++)
    {
        line = Font8x16[idx][row];

        /* 构建一行（宽度为 char_w 个像素）的缓冲 */
        pos = 0;
        for (col = 0; col < FONT8X16_WIDTH; col++)
        {
            uint16_t color = (line & (0x80u >> col)) ? fg_color : bg_color;
            uint8_t  hi    = color >> 8;
            uint8_t  lo    = color & 0xFF;

            for (sc = 0; sc < scale; sc++)
            {
                row_buf[pos++] = hi;
                row_buf[pos++] = lo;
            }
        }

        /* 同一行内容重复 scale 次 */
        for (sr = 0; sr < scale; sr++)
            ST7789_SPI_Transmit_DMA_Blocking(row_buf, char_w * 2);
    }

    ST7789_CS_HIGH();
}

/**
 * @brief 绘制带缩放的字符串，带背景色
 */
void ST7789_DrawString_Scaled(uint16_t x, uint16_t y, const char *str,
                               uint16_t fg_color, uint16_t bg_color, uint8_t scale)
{
    uint16_t cx = x;
    uint16_t char_w;

    if (str == (void *)0)
        return;

    if (scale == 0) scale = 1;
    if (scale > 4)  scale = 4;

    char_w = FONT8X16_WIDTH * scale;

    while (*str)
    {
        if (cx + char_w > ST7789_WIDTH)
            break;

        ST7789_DrawChar_Scaled(cx, y, *str, fg_color, bg_color, scale);
        cx += char_w;
        str++;
    }
}

/**
 * @brief  绘制一条线段（Bresenham 算法，调用 ST7789_DrawPixel）
 * @param  x0, y0 : 起点坐标
 * @param  x1, y1 : 终点坐标
 * @param  color   : RGB565 颜色
 */
void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int16_t dx, dy;          // 差值（带符号，用于判断步进方向）
    int16_t sx, sy;          // 步进方向（+1 或 -1）
    int16_t err, e2;         // 误差项
    int16_t x, y;

    /* 计算水平/垂直差值（取绝对值） */
    dx = (x1 >= x0) ? (int16_t)(x1 - x0) : (int16_t)(x0 - x1);
    dy = (y1 >= y0) ? (int16_t)(y1 - y0) : (int16_t)(y0 - y1);

    /* 确定步进方向 */
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;

    /* 误差初值 */
    err = dx - dy;

    x = (int16_t)x0;
    y = (int16_t)y0;

    while (1)
    {
        /* 绘制当前点（DrawPixel 已包含边界检查） */
        ST7789_DrawPixel((uint16_t)x, (uint16_t)y, color);

        /* 如果到达终点，退出 */
        if (x == (int16_t)x1 && y == (int16_t)y1)
            break;

        e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y += sy;
        }
    }
}