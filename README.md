<img width="4624" height="2080" alt="微信图片_20260822110154_68_43" src="https://github.com/user-attachments/assets/79da3afa-4c2a-40e4-b394-7dd4bdeac683" />
<img width="4624" height="2080" alt="微信图片_20260822110157_69_43" src="https://github.com/user-attachments/assets/170498c7-97e0-4816-b69e-8e1b60643c97" />


# 基于 STM32F407 的实时信号采集与分析平台


## 项目简介

本项目基于 STM32F407ZGT6 设计实现了一套实时信号采集与分析平台，采用 ADC 多通道扫描、DMA 双缓冲（Ping-Pong Buffer）、FreeRTOS 多任务调度以及 USB CDC 高速通信，实现双通道模拟信号的连续采集、实时波形显示与数据上传。

系统可应用于：

* 传感器数据监测
* 实时波形显示
* 数据采集终端
* 简易数字示波器
* 嵌入式信号分析系统

---

## 项目特点

### DMA 双缓冲连续采样

采用 DMA Double Buffer（乒乓缓冲）机制：

ADC → DMA(M0)
ADC → DMA(M1)

实现：

* 采样与处理并行执行
* 避免数据覆盖
* 长时间连续运行无丢帧

---

### FreeRTOS 多任务架构

系统采用 FreeRTOS 构建实时任务调度：

| 任务           | 功能   |
| ------------ | ---- |
| ADC_Task     | 数据采集 |
| Process_Task | 数据处理 |
| LCD_Task     | 波形显示 |
| USB_Task     | 数据上传 |
| System_Task  | 状态监控 |

任务间通过：

* Ring Buffer
* Task Notify
* Queue

完成数据同步与通信。

---

### TFT 实时波形显示

显示器：

* ST7789
* 240×240 TFT LCD

实现：

* 双通道波形显示
* 波形滚动刷新
* 峰值显示
* 实时数据显示

采用列刷新算法降低刷新开销，实现：

* 25~30FPS 刷新率
* 无明显拖影
* 无撕裂现象

---

### USB CDC 数据上传

基于 USB CDC 实现虚拟串口通信。

支持：

* 实时数据上传
* PC 数据记录
* 上位机分析
* 在线调试

传输速率：

300~500KB/s

---



## 硬件平台

MCU：

STM32F407ZGT6

显示器：

ST7789 TFT LCD

开发环境：

* STM32CubeMX
* Keil MDK
* FreeRTOS
* HAL Library

调试工具：

* ST-Link V2
* Logic Analyzer
* Oscilloscope

---

## 性能指标

| 项目      | 指标            |
| ------- | ------------- |
| ADC采样率  | 50kSPS        |
| 采样通道数   | 2             |
| DMA模式   | Double Buffer |
| LCD刷新率  | 25~30FPS      |
| USB传输速率 | 300~500KB/s   |
| 连续运行时间  | 24h+          |
| 数据丢失率   | 0             |

---

## 项目亮点

* ADC + DMA 双缓冲连续采样
* Ring Buffer 数据解耦
* FreeRTOS 多任务调度
* USB CDC 高速通信
* ST7789 实时波形显示
* 长时间稳定运行测试

---

## 项目演示

### 实时波形显示

支持双通道信号同步显示。

### USB 数据上传

实时上传采样数据至 PC 端。

### 长时间稳定运行

连续运行 24 小时以上无数据丢失。

---

## 技术栈

STM32F407 / C / FreeRTOS / ADC / DMA Double Buffer / Ring Buffer / SPI / ST7789 / USB CDC / HAL Library

---

## 后续优化方向

* FFT 频谱分析
* 数字滤波算法
* 数据存储（SD卡）
* 上位机波形分析软件
* 多通道扩展
* 网络数据传输（MQTT）

