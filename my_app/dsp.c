#include "dsp.h"
#include <stdio.h>
#include <sys/types.h>

char text[50];//显示专用数组

u_int16_t adc1_val;//光敏电阻，单位mv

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
 {
  
  sprintf(text, "ADC: %4d mV", adc1_val);
  ST7789_DrawString(10, 30, text, ST7789_WHITE, ST7789_BLACK);


}