# STM32F103ZET6 引脚分配图

> 本文档整理「机房环境监控系统」项目所使用的主控 **STM32F103ZET6（LQFP144）** 的引脚分配情况。
> 所有引脚均从项目源码中提取，与实际驱动文件一一对应。

---

## 目录

1. [引脚分组总览](#1-引脚分组总览)
2. [完整引脚分配表](#2-完整引脚分配表)
3. [按端口分组详解](#3-按端口分组详解)
4. [关键说明](#4-关键说明)
5. [未使用但需注意的最小系统引脚](#5-未使用但需注意的最小系统引脚)

---

## 1. 引脚分组总览

本项目用到的 IO 集中在五个 GPIO 端口：**PA、PB、PC、PD、PF**。

```mermaid
flowchart LR
    CHIP(["STM32F103ZET6<br/>LQFP144"])
    CHIP --- PA["PA<br/>USART1 调试"]
    CHIP --- PB["PB<br/>IIC / 蜂鸣器"]
    CHIP --- PC["PC<br/>USART3 / 心跳灯"]
    CHIP --- PD["PD<br/>USART2 / LCD 显示"]
    CHIP --- PF["PF<br/>LED / ADC / DHT11 / 雨滴"]

    PA --- PA9["PA9 · USART1_TX"]
    PA --- PA10["PA10 · USART1_RX"]

    PB --- PB6["PB6 · IIC_SCL"]
    PB --- PB7["PB7 · IIC_SDA"]
    PB --- PB8["PB8 · 蜂鸣器"]

    PC --- PC10["PC10 · USART3_TX"]
    PC --- PC11["PC11 · USART3_RX"]
    PC --- PC13["PC13 · 心跳灯"]

    PD --- PD5["PD5 · USART2_TX"]
    PD --- PD6["PD6 · USART2_RX"]
    PD --- PD8["PD8~PD11 · LCD(SPI/DC/BLK/RST/CS)"]

    PF --- PF0["PF0~PF7 · LED1~LED8"]
    PF --- PF8["PF8 · DHT11"]
    PF --- PF9["PF9 · ADC3 烟雾"]
    PF --- PF10["PF10 · ADC3 光照"]
    PF --- PF11["PF11 · 雨滴"]
```

---

## 2. 完整引脚分配表

| 端口引脚 | 外设 | 功能 | GPIO 模式 | 对应驱动文件 |
|---------|------|------|-----------|--------------|
| PA9 | USART1_TX | printf 调试输出 | 复用推挽输出 | `Drivers/usart.c` |
| PA10 | USART1_RX | 调试接收 | 浮空输入 | `Drivers/usart.c` |
| PB3 | SPI_SCK | LCD 时钟线 | 推挽输出 | `Public/MySPI.c` |
| PB5 | SPI_MOSI | LCD 数据线 | 推挽输出 | `Public/MySPI.c` |
| PB6 | IIC_SCL | EEPROM 时钟线 | 推挽输出 | `Public/iic.c` |
| PB7 | IIC_SDA | EEPROM 数据线 | 推挽输出 / 上拉输入 | `Public/iic.c` |
| PB8 | BEEP | 蜂鸣器 | 推挽输出 | `Drivers/beep.c` |
| PC10 | USART3_TX | 配置下发（部分重映射） | 复用推挽输出 | `Drivers/usart3.c` |
| PC11 | USART3_RX | 配置下发（部分重映射） | 浮空输入 | `Drivers/usart3.c` |
| PC13 | LED | 心跳灯 | 推挽输出 | `App/heart/heart_task.c` |
| PD5 | USART2_TX | 与 ESP32 通信（完全重映射） | 复用推挽输出 | `Drivers/usart2.c` |
| PD6 | USART2_RX | 与 ESP32 通信（完全重映射） | 浮空输入 | `Drivers/usart2.c` |
| PD8 | LCD_DC | 数据/命令选择 | 推挽输出 | `Drivers/lcd.h` |
| PD9 | LCD_BLK | 背光控制 | 推挽输出 | `Drivers/lcd.h` |
| PD10 | LCD_RST | 复位 | 推挽输出 | `Drivers/lcd.h` |
| PD11 | LCD_CS | 片选 | 推挽输出 | `Public/MySPI.c` |
| PF0~PF7 | LED1~LED8 | 告警指示 | 推挽输出 | `Drivers/led.c` |
| PF8 | DHT11 | 温湿度（单总线） | 推挽输出 / 上拉输入 | `Drivers/dht11.c` |
| PF9 | ADC3_IN7 | 烟雾传感器 | 模拟输入 | `Drivers/adc.c` |
| PF10 | ADC3_IN8 | 光照传感器 | 模拟输入 | `Drivers/adc.c` |
| PF11 | RAIN | 雨滴/漏水检测 | 下拉输入 | `Drivers/rain.c` |

---

## 3. 按端口分组详解

### 3.1 PA 端口 —— USART1 调试

| 引脚 | 外设 | 功能 | 模式 |
|------|------|------|------|
| PA9 | USART1_TX | printf 调试输出 | 复用推挽输出 |
| PA10 | USART1_RX | 调试接收 | 浮空输入 |

> **说明**：USART1 用于 `printf` 调试输出（通过 `fputc` 重定向），波特率 115200。所有 `printf(...)` 的字符从 PA9 发出。

### 3.2 PB 端口 —— IIC + 蜂鸣器 + LCD SPI

| 引脚 | 外设 | 功能 | 模式 |
|------|------|------|------|
| PB3 | SPI_SCK | ST7789 LCD 时钟线 | 推挽输出 |
| PB5 | SPI_MOSI | ST7789 LCD 数据线 | 推挽输出 |
| PB6 | IIC_SCL | AT24C02 EEPROM 时钟线 | 推挽输出 |
| PB7 | IIC_SDA | AT24C02 EEPROM 数据线 | 推挽输出 / 上拉输入 |
| PB8 | BEEP | 蜂鸣器 | 推挽输出 |

> **说明**：PB6/PB7 用软件模拟 IIC 时序读写 AT24C02，用于配置持久化存储。PB8 蜂鸣器低电平触发。PB3/PB5 用作软件模拟 SPI（MySPI）驱动 ST7789 LCD；注意 **PB3/PB5 默认是 JTAG 引脚**，初始化时需关闭 JTAG 功能。

### 3.3 PC 端口 —— USART3 + 心跳灯

| 引脚 | 外设 | 功能 | 模式 |
|------|------|------|------|
| PC10 | USART3_TX | 配置下发（部分重映射） | 复用推挽输出 |
| PC11 | USART3_RX | 配置下发（部分重映射） | 浮空输入 |
| PC13 | LED | 心跳灯 | 推挽输出 |

> **说明**：USART3 通过 `GPIO_PartialRemap_USART3` 部分重映射，把默认的 PB10/PB11 映射到 PC10/PC11，用于接收上位机下发的 JSON 配置。PC13 心跳灯：正常闪烁表示系统正常，常亮表示故障。

### 3.4 PF 端口 —— LED + ADC + DHT11 + 雨滴

| 引脚 | 外设 | 功能 | 模式 |
|------|------|------|------|
| PF0~PF7 | LED1~LED8 | 告警指示 | 推挽输出 |
| PF8 | DHT11 | 温湿度（单总线） | 推挽输出 / 上拉输入 |
| PF9 | ADC3_IN7 | 烟雾传感器 | 模拟输入 |
| PF10 | ADC3_IN8 | 光照传感器 | 模拟输入 |
| PF11 | RAIN | 雨滴/漏水检测 | 下拉输入 |

> **说明**：PF 端口使用最密集（PF0~PF11 全部占用）。PF9/PF10 分别对应 ADC3 的通道 7/8，采样 5 次取平均。PF11 雨滴传感器 `0` 表示检测到有水。

### 3.5 PD 端口 —— USART2 + LCD

| 引脚 | 外设 | 功能 | 模式 |
|------|------|------|------|
| PD5 | USART2_TX | 与 ESP32 通信（完全重映射） | 复用推挽输出 |
| PD6 | USART2_RX | 与 ESP32 通信（完全重映射） | 浮空输入 |
| PD8 | LCD_DC | 数据/命令选择 | 推挽输出 |
| PD9 | LCD_BLK | 背光控制 | 推挽输出 |
| PD10 | LCD_RST | 复位 | 推挽输出 |
| PD11 | LCD_CS | 片选 | 推挽输出 |

> **说明**：PD5/PD6 是 USART2 完全重映射后的引脚（默认 PA2/PA3），用于向 ESP32-C3 发送 AT 指令。PD8~PD11 是 ST7789 LCD 的控制线，其中 PD11 由 MySPI 软件模拟控制。

---

## 4. 关键说明

### 4.1 电平逻辑

- **LED、蜂鸣器、心跳灯**：`GPIO_Mode_Out_PP` 推挽输出，**低电平点亮、高电平熄灭**（`LED1=0` 表示亮，`LED1=1` 表示灭）。
- **雨滴传感器**：`0` = 有水/漏水，`1` = 无水。
- **DHT11**：单总线，读取时需在推挽输出和上拉输入之间动态切换。

### 4.2 USART3 部分重映射

```c
GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, ENABLE);
```

USART3 默认引脚是 PB10/PB11，开启部分重映射后变为 **PC10/PC11**。

### 4.3 ADC 通道对应

| GPIO | ADC 通道 |
|------|----------|
| PF9 | ADC3_IN7（烟雾） |
| PF10 | ADC3_IN8（光照） |

代码中调用 `Get_ADC_Value(ADC_Channel_7, 5)` 和 `Get_ADC_Value(ADC_Channel_8, 5)`，分别对应 PF9、PF10。

### 4.4 IIC 引脚

AT24C02 EEPROM 的 IIC 采用 **GPIO 软件模拟**（非硬件 IIC），SCL=PB6、SDA=PB7。

### 4.5 USART2 完全重映射

```c
GPIO_PinRemapConfig(GPIO_Remap_USART2, ENABLE);
```

USART2 默认引脚是 PA2/PA3，开启完全重映射后变为 **PD5/PD6**，用于与 ESP32-C3 的 AT 串口通信（115200 8N1）。

### 4.6 LCD（ST7789）SPI 引脚

LCD 通过**软件模拟 SPI（MySPI）**驱动，共 6 根控制线：

| 引脚 | 功能 |
|------|------|
| PB3 | SPI 时钟（SCK） |
| PB5 | SPI 数据（MOSI/SDA） |
| PD11 | 片选（CS） |
| PD8 | 数据/命令选择（DC） |
| PD9 | 背光（BLK） |
| PD10 | 复位（RST） |

> 屏幕型号 ST7789，分辨率 240×320，RGB565。**PB3/PB5 复用 JTAG 引脚**，初始化时需先使能 AFIO 时钟并关闭 JTAG（`GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE)`）。

---

## 5. 未使用但需注意的最小系统引脚

| 引脚 | 功能 | 说明 |
|------|------|------|
| VDD / VSS | 电源 | 3.3V / GND（多组，需全部连接） |
| NRST | 复位 | 低电平复位 |
| BOOT0 | 启动模式 | 默认接低（从 Flash 启动） |
| BOOT1 | 启动模式 | 默认接低 |
| PD0 / PD1 | 晶振 | 8MHz 主晶振（OSC_IN/OSC_OUT） |
| PC14 / PC15 | 晶振 | 32.768kHz RTC 晶振（OSC32_IN/OSC32_OUT） |
