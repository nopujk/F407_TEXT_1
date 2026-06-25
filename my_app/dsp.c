#include "dsp.h"
#include "ST7789.h"
#include "st7789.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_rtc.h"
#include <stdint.h>

#define Filter 0.15f  //取值0.1-0.2 公式：本次输出=α×本次采样值+(1-α)×上次输出值（一阶低通滤波）

char text[50];//显示专用数组

RTC_TimeTypeDef sTime = {0};//RTC时钟 时分秒
RTC_DateTypeDef sDate = {0};//RTC日期 年月日

uint16_t adc_double_buffer[4]; //两个ADC的双缓冲数组
uint16_t mv1,mv2;//两个ADC的实际值
volatile uint16_t adc_clean_data[2]; // 应用层数组

uint8_t wave1[240];//波形缓存
uint8_t wave2[240];
static int old_wave1[240] = {240}; // 保存上一帧波形
static int old_wave2[240] = {240}; // 保存上一帧波形

uint8_t write_index = 0;//波形索引

/////////////////////////*****************************************************//////////////// */
void adc_start(void) //adcDMA轮询传输的开始函数
{HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_double_buffer, 4);}

void Wave_Push(uint16_t ch1, uint16_t ch2)//环形缓冲区，简略版
{
    wave1[write_index] = ch1;
    wave2[write_index] = ch2;

    write_index++;

    if(write_index >= 240)
        write_index = 0;
}

void adc_read(void)
{
    uint16_t sensor1_raw = adc_clean_data[0]; //第一个ADC的干净值 光敏
    uint16_t sensor2_raw = adc_clean_data[1]; //第二个ADC的干净值 电位器
  
    mv1 = (uint16_t)(3300UL * sensor1_raw / 4095UL);
    mv2 = (uint16_t)(3300UL * sensor2_raw / 4095UL);

    HAL_RTC_GetTime(&hrtc,&sTime,RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc,&sDate,RTC_FORMAT_BIN);
}

///////////////////////////////////////*********************************************************** */
//lcd刷新函数，后面会把需要计算的步骤移出
void lcd_show_val(void)
 {char text[50];

    snprintf(text, sizeof(text), "CH1: %4u mV", mv1);
    ST7789_DrawString(10, 30, text, ST7789_WHITE,ST7789_BLACK);

    snprintf(text, sizeof(text), "CH2: %4u mV", mv2);
    ST7789_DrawString(10, 50, text, ST7789_WHITE,ST7789_BLACK);

    snprintf(text, sizeof(text), "TIME: %2d:%2d:%2d",sTime.Hours,sTime.Minutes,sTime.Seconds);
    ST7789_DrawString(10, 70, text, ST7789_WHITE,ST7789_BLACK); 

    snprintf(text, sizeof(text), "DATE: %2d:%2d:%2d",sDate.Year,sDate.Month,sDate.Date);
    ST7789_DrawString(10, 90, text, ST7789_WHITE,ST7789_BLACK); 

    int len = sprintf(text,"%d.%03d,%d.%03d\r\n",mv1/1000,mv1%1000,mv2/1000,mv2%1000);
    CDC_Transmit_FS((uint8_t *)text, len);


 }

//在LCD上显示波形
void lcd_show_line(void)
{
    Wave_Push(mv1/10, mv2/10);   // 更新 wave1 数组
    for (int i = 0; i < 240; i++) 
    {
        // 1. 用背景色擦除旧线段
        ST7789_DrawLine(i,old_wave1[i], i+1, old_wave1[i+1], ST7789_BLACK);
        ST7789_DrawLine(i,old_wave2[i], i+1, old_wave2[i+1], ST7789_BLACK);
        // 2. 绘制新线段
        ST7789_DrawLine(i,wave1[i], i+1, wave1[i+1], ST7789_RED);
        ST7789_DrawLine(i,wave2[i], i+1, wave2[i+1], ST7789_BLUE);
        // 更新备份
        old_wave1[i] = wave1[i];
        old_wave2[i] = wave2[i];
    }

}

void lcd_show(void)
{ static uint8_t show_mode=0;
if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_8)==GPIO_PIN_SET)
{
show_mode=1;
ST7789_Fill(ST7789_BLACK);
}
else
{show_mode=0;
ST7789_Fill(ST7789_BLACK);
}

if (show_mode == 0) {lcd_show_val();} 
else {lcd_show_line();}
}

 /////////////////////////////////*********************************************** */
 // 半传输完成回调：此时 DMA 已经填满了前一半数据（adc_double_buffer[0] 和 [1]）
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_clean_data[0] = (uint16_t)(Filter*adc_double_buffer[0]+(1.0f-Filter)*adc_clean_data[0]);
        adc_clean_data[1] = (uint16_t)(Filter*adc_double_buffer[1]+(1.0f-Filter)*adc_clean_data[1]);
    }
}

// 传输完全完成回调：此时 DMA 已经填满了后一半数据（adc_double_buffer[2] 和 [3]）
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_clean_data[0] = (uint16_t)(Filter*adc_double_buffer[2]+(1.0f-Filter)*adc_clean_data[0]);
        adc_clean_data[1] = (uint16_t)(Filter*adc_double_buffer[3]+(1.0f-Filter)*adc_clean_data[1]);
    }
}