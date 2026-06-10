#include "dsp.h"
#include <stdint.h>

#define Filter 0.15f  //取值0.1-0.2 公式：本次输出=α×本次采样值+(1?α)×上次输出值（一阶低通滤波）

char text[50];//显示专用数组

uint16_t adc_double_buffer[4]; //两个ADC的双缓冲数组

volatile uint16_t adc_clean_data[2]; // 应用层数组

volatile uint8_t adc_data_ready = 0; // 数据更新标志


void adc_read(void) //adcDMA轮询传输的开始函数
{HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_double_buffer, 4);}

//lcd刷新函数，后面把需要计算的步骤移出

void lcd_show(void)
 {char text[50];

    uint16_t sensor1_raw = adc_clean_data[0]; //第一个ADC的干净值 光敏
    uint16_t sensor2_raw = adc_clean_data[1]; //第二个ADC的干净值 电位器
  

    uint16_t mv1 = (uint16_t)(3300UL * sensor1_raw / 4095UL);
    uint16_t mv2 = (uint16_t)(3300UL * sensor2_raw / 4095UL);

    snprintf(text, sizeof(text), "CH1: %4u mV", mv1);
    ST7789_DrawString(10, 30, text, ST7789_WHITE, ST7789_BLACK);

    snprintf(text, sizeof(text), "CH2: %4u mV", mv2);
    ST7789_DrawString(10, 50, text, ST7789_WHITE, ST7789_BLACK);

    snprintf(text, sizeof(text), "%ld", uwTick);
    ST7789_DrawString(10, 70, text, ST7789_WHITE, ST7789_BLACK); 

 }

 // 半传输完成回调：此时 DMA 已经填满了前一半数据（adc_double_buffer[0] 和 [1]）
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_clean_data[0] = (uint16_t)(Filter*adc_double_buffer[0]+(1.0f-Filter)*adc_clean_data[0]);
        adc_clean_data[1] = (uint16_t)(Filter*adc_double_buffer[1]+(1.0f-Filter)*adc_clean_data[1]);
        adc_data_ready = 1; // 标记数据已更新
    }
}

// 传输完全完成回调：此时 DMA 已经填满了后一半数据（adc_double_buffer[2] 和 [3]）
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_clean_data[0] = (uint16_t)(Filter*adc_double_buffer[2]+(1.0f-Filter)*adc_clean_data[0]);
        adc_clean_data[1] = (uint16_t)(Filter*adc_double_buffer[3]+(1.0f-Filter)*adc_clean_data[1]);
        adc_data_ready = 1; // 标记数据已更新
    }
}


