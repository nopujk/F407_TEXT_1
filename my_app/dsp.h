#ifndef __dsp_H
#define __dsp_H

#include "all_head.h"

void adc_read(void);//ADC比较占用时间，单独拿出来刷新
double get_adc(ADC_HandleTypeDef *hadc);
void lcd_show(void);
extern volatile uint8_t adc_data_ready; // 数据更新标志

#endif /* __ST7789_H */
