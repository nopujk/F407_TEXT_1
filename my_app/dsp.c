#include "dsp.h"
#include <stdio.h>

char text[50];//显示专用数组

uint16_t adc1_val;//光敏电阻，单位mv

void adc_read(void) 
{
  uint32_t val;
  HAL_ADC_Start(&hadc1);
  if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
   {val = HAL_ADC_GetValue(&hadc1);}

  HAL_ADC_Stop(&hadc1);

  adc1_val = 3300.0f * val / 4096; // 电压，单位mV，直接传整数
}

void lcd_show(void)
 {char text[32];

    HAL_ADC_Start(&hadc1);

    HAL_ADC_PollForConversion(&hadc1, 10);
    uint16_t raw1 = HAL_ADC_GetValue(&hadc1);

    HAL_ADC_PollForConversion(&hadc1, 10);
    uint16_t raw2 = HAL_ADC_GetValue(&hadc1);

    HAL_ADC_Stop(&hadc1);

    uint16_t mv1 = (uint16_t)(3300UL * raw1 / 4095UL);
    uint16_t mv2 = (uint16_t)(3300UL * raw2 / 4095UL);

    snprintf(text, sizeof(text), "CH1: %4u mV", mv1);
    ST7789_DrawString(10, 30, text, ST7789_WHITE, ST7789_BLACK);

    snprintf(text, sizeof(text), "CH2: %4u mV", mv2);
    ST7789_DrawString(10, 50, text, ST7789_WHITE, ST7789_BLACK);
 }
