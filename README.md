# 机房环境监控系统 — 超详细项目讲解

> 本文档对整套「机房环境监控系统」进行逐文件、逐函数、逐结构体的超详细讲解。
> 系统分为两个部分：**STM32 下位机（采集 + 执行 + 配置存储）** 和 **Qt 上位机（串口配置下发工具）**。
> 两部分通过 **USART 串口 + JSON 文本协议** 通信。

---

## 目录

1. [项目概述](#1-项目概述)
2. [系统整体架构与数据流](#2-系统整体架构与数据流)
   - 含 3 张模块间调用时序图（启动 / 采集告警 / 配置下发）
3. [目录结构总览](#3-目录结构总览)
4. [STM32 下位机详解](#4-stm32-下位机详解)
   - 4.1 User 层
   - 4.2 App 层（业务任务）
   - 4.3 Drivers 层（外设驱动）
   - 4.4 Public 层（公共库）
   - 4.5 FreeRTOS 配置
   - 4.6 Libraries 层（标准外设库）
5. [Qt 上位机详解](#5-qt-上位机详解)
6. [数据结构汇总](#6-数据结构汇总)
7. [通信协议（JSON 格式）](#7-通信协议json-格式)

---

## 1. 项目概述

本项目是一个基于 **STM32F103（高密度型号，STM32F10x_HD）** 的机房环境监控系统，运行 **FreeRTOS** 实时操作系统。下位机负责：

- 采集机房环境数据：温湿度（DHT11）、烟雾（ADC）、光照（ADC）、雨滴/漏水（GPIO）；
- 根据用户下发的阈值进行告警与控制（LED、蜂鸣器）；
- 接收上位机下发的配置 JSON，解析后存入 **AT24C02 EEPROM**，断电不丢失；
- 开机自动从 EEPROM 读取配置并生效。

上位机是一个 **Qt（Qt6）** 桌面程序，通过串口向下位机下发两种配置：**阈值配置** 和 **网络配置**，格式为 JSON。

---

## 2. 系统整体架构与数据流

### 2.1 下位机启动流程

```
main()
  ├─ systick_init()                    // 滴答定时器（FreeRTOS 心跳）
  ├─ NVIC_PriorityGroupConfig(Group4)  // 4 位抢占优先级
  ├─ usart_init(115200)                // USART1（printf 调试口）
  └─ freertos_start()                  // 进入 FreeRTOS
       ├─ xTaskCreate(start_task_fun)  // 创建启动任务
       └─ vTaskStartScheduler()        // 启动调度器
            └─ start_task_fun()        // 启动任务（一次性初始化）
                 ├─ xQueueCreate(5, 200)   // 配置消息队列
                 ├─ heartInit()            // 心跳灯 PC13
                 ├─ gatherInit()           // DHT11 + ADC + 雨滴
                 ├─ configInit()           // EEPROM 加载 + USART3
                 ├─ executeInit()          // LED + 蜂鸣器 + 阈值加载
                 ├─ createHeartTask()      // 心跳任务
                 ├─ createGatherTask()     // 采集任务
                 ├─ createExecuteTask()    // 执行任务
                 ├─ createConfigTask()     // 配置任务
                 └─ vTaskDelete(NULL)      // 启动任务自删除
```

### 2.2 四个业务任务职责

| 任务 | 入口函数 | 周期 | 职责 |
|------|----------|------|------|
| 心跳任务 | `start_heart_fun` | 1s | PC13 LED 闪烁表示系统正常，故障时常亮 |
| 采集任务 | `start_gather_fun` | 1s | 采集温湿度/烟雾/光照/雨滴，清洗转换后交给执行任务 |
| 执行任务 | `start_execute_fun` | 500ms | 根据阈值判定告警、控制 LED/蜂鸣器 |
| 配置任务 | `start_config_fun` | 阻塞 | USART3 收 JSON → 解析 → 存 EEPROM |

### 2.3 配置下发数据流

```
Qt 上位机  --USART3 串口-->  STM32 USART3 RXNE 中断
                                 │ 收满 \r\n 一帧
                                 ▼
                        FreeRTOS 队列（按值复制）
                                 │
                                 ▼
                        config_task 取出
                                 │
                                 ▼
                        jsmn 解析 JSON
                                 │
                                 ▼
                        g_config 结构体
                                 │
                                 ▼
                        AT24C02 EEPROM（断电保存）
                                 │ 开机
                                 ▼
                        execute_task 读取 → thData 生效
```

### 2.4 模块间调用时序图

#### ① 系统启动时序

```mermaid
sequenceDiagram
    participant main as main.c
    participant Sys as systick.c
    participant RTOS as FreeRTOS
    participant Start as start_task
    participant Heart as heart_task
    participant Gather as gather_task
    participant Config as config_task
    participant Exec as execute_task

    main->>Sys: systick_init() 配置 1ms 心跳
    main->>main: NVIC_PriorityGroupConfig(Group4)
    main->>RTOS: freertos_start()
    RTOS->>Start: 创建并运行 start_task
    Start->>Start: xQueueCreate(5,200) 创建配置队列
    Start->>Heart: heartInit() 初始化 PC13
    Start->>Gather: gatherInit() 初始化 DHT11/ADC/雨滴
    Start->>Config: configInit() 加载EEPROM + 初始化USART3
    Start->>Exec: executeInit() 从 g_config 拷贝阈值 + 初始化LED/蜂鸣器
    Start->>RTOS: 创建 4 个业务任务
    Start->>Start: vTaskDelete(NULL) 自删除
    RTOS-->>Heart: 心跳任务运行
    RTOS-->>Gather: 采集任务运行
    RTOS-->>Config: 配置任务运行
    RTOS-->>Exec: 执行任务运行
```

**启动时序说明**：

1. `main()` 只做三件事：配置 1ms 心跳、设置中断分组、初始化 USART1（printf），随后立刻交给 `freertos_start()`，不再参与业务逻辑。
2. `start_task` 是**一次性初始化任务**，在临界区内完成「建队列 → 初始化外设 → 建任务」三步后 `vTaskDelete(NULL)` 自删除，保证初始化原子完成、只跑一次。
3. **关键顺序**：`configInit()` 被特意放在 `executeInit()` **之前**——因为 `executeInit()` 要从 `g_config`（由 `configInit()` 从 EEPROM 加载）拷贝阈值。顺序反了阈值就会是空值/默认值。
4. 配置队列在 `configInit()` 之前创建，保证 USART3 中断一旦触发，`xQueueSendToBackFromISR` 有合法队列可用。
5. 四个业务任务创建后，由调度器按优先级（均为 5，时间片轮转）并发运行。

#### ② 数据采集与告警时序

```mermaid
sequenceDiagram
    participant G as gather_task
    participant DHT as DHT11 驱动
    participant ADC as ADC3 驱动
    participant Rain as rain 驱动
    participant Handler as dataHandler
    participant Exec as execute_task
    participant LED as led/beep

    loop 每 1 秒
        G->>DHT: DHT11_Read_Data(&temp,&humi)
        G->>ADC: Get_ADC_Value(通道7,5) 烟雾
        G->>ADC: Get_ADC_Value(通道8,5) 光照
        G->>Rain: RAIN_DATA 雨滴
        G->>Handler: dataHandler(&data)
        Handler->>Handler: clearData() 滤波（连续10次异常→heartState=0）
        Handler->>Handler: processData() 标定 0~100
        Handler-->>Handler: 写入 targetData
    end

    loop 每 500ms
        Exec->>Exec: 读 thData.state 位
        Exec->>Exec: alarmContrl() 阈值判断
        Exec->>LED: 超阈值→LED点亮 / 蜂鸣器
    end
```

**采集与告警时序说明**：

1. 这是两个**相互独立、周期不同**的循环：采集任务每 1s 采集一次，执行任务每 500ms 判断一次，通过全局变量 `targetData` 解耦（生产者/消费者模式）。
2. **采集侧**（`gather_task`）依次读取四路传感器，封装成 `GatherData` 后交给 `dataHandler`：
   - `clearData()` 做滤波：温度 ≥166（DHT11 读失败特征值）视为异常，连续 10 次才判定设备故障，避免单次抖动误报；
   - `processData()` 做标定：把 ADC 原始值 0~4095 换算成 0~100 百分比（烟雾 `/40`，光照取反 `100-x/40`）。
3. **执行侧**（`execute_task`）先读 `thData.state` 的四个位，按位分发到 `showContrl/alarmContrl/airContrl/curtainContrl`；其中 `alarmContrl` 逐项比较 `targetData` 与阈值，超阈值点亮对应 LED 并触发蜂鸣器。
4. 注意：当前 `airContrl`（红外）、`curtainContrl`（电机）为**预留空实现**，`showContrl` 待接入 lvgl/LCD。

#### ③ 配置下发时序

```mermaid
sequenceDiagram
    participant Qt as Qt 上位机
    participant UART as USART3 中断
    participant Q as 消息队列
    participant Config as config_task
    participant JSMN as jsmn 解析
    participant EEPROM as AT24C02

    Qt->>UART: 发送 JSON + "\r\n"
    UART->>UART: 收满一帧（剔除\r）
    UART->>Q: xQueueSendToBackFromISR(按值复制)
    Q-->>Config: xQueueReceive 取出
    Config->>JSMN: ConfigStore_ParseAndSave(buff)
    JSMN->>JSMN: 按 configtype 分支解析
    JSMN->>EEPROM: 写入 g_config 结构体
    Config-->>Config: printf("config saved ok")

    Note over EEPROM,Config: 下次开机 ConfigStore_Init() 从 EEPROM 读回并生效
```

**配置下发时序说明**：

1. Qt 端用 `QJsonDocument::toJson(Compact)` 生成**无空格紧凑 JSON**，末尾追加 `\r\n`——正好匹配下位机 USART3 以 `\r\n` 判一帧结束的逻辑。
2. USART3 中断收满一帧后，剔除末尾 `\r`，`memcpy` 到局部数组并补 `'\0'`，再 `xQueueSendToBackFromISR` **按值复制**入队（不是发指针，避免中断返回后野指针）。
3. `config_task` 用 `xQueueReceive(..., portMAX_DELAY)` 阻塞等待，收到即调 `ConfigStore_ParseAndSave`：
   - jsmn 先解析出 token，再按 `configtype` 字段分支（1=阈值、2=网络）；
   - 用 `Config_GetUint`/`Config_GetStr` 按 key 取出值，写入 `g_config` 对应字段。
4. 最后 `ConfigStore_Save()` 把 `g_config` 整体写入 AT24C02（先写魔数 `0x5A 0xA5`，再写结构体），实现断电保存；下次开机 `ConfigStore_Init()` 读回并打印、生效。

---

## 3. 目录结构总览

```
19.ComputerRoomMonitoring/
├── User/                       # 用户层：入口 + 中断 + 外设库配置
│   ├── main.c                  # 程序入口
│   ├── stm32f10x_it.c          # 中断服务函数（异常处理）
│   ├── stm32f10x_it.h
│   └── stm32f10x_conf.h        # 标准外设库配置头
├── App/                        # 应用层：业务任务
│   ├── common/                 # 公共模块
│   │   ├── freeRTOS_task.c/.h  # 启动任务 + 任务创建 + 队列
│   │   ├── GatherDataHandlerMemory.c/.h  # 数据清洗与转换
│   │   └── THdata.h            # 阈值结构体
│   ├── heart/                  # 心跳任务
│   │   └── heart_task.c/.h
│   ├── gather/                 # 采集任务
│   │   └── gather_task.c/.h
│   ├── executer/               # 执行任务
│   │   └── execute_task.c/.h
│   └── config/                 # 配置任务 + 配置存储
│       ├── config_task.c/.h    # 配置任务
│       ├── config_store.c/.h   # EEPROM 配置存储
│       └── jsmn.h              # JSON 解析库（单头文件）
├── Drivers/                    # 驱动层：外设驱动
│   ├── usart.c/.h              # USART1 + printf 重定向
│   ├── usart3.c/.h             # USART3 接收中断
│   ├── adc.c/.h                # ADC3
│   ├── dht11.c/.h              # DHT11 温湿度
│   ├── led.c/.h                # 8 路 LED
│   ├── beep.c/.h               # 蜂鸣器
│   ├── rain.c/.h               # 雨滴传感器
│   └── 24cxx.c/.h              # AT24C02 EEPROM
├── Public/                     # 公共库
│   ├── iic.c/.h                # 软件模拟 IIC
│   ├── systick.c/.h            # 滴答定时器 + 延时
│   └── system.h                # 位带操作宏
├── FreeRTOS/                   # FreeRTOS 内核 + 移植 + 配置
│   ├── include/                # 内核头文件 + FreeRTOSConfig.h
│   ├── portable/               # 移植层（RVDS/ARM_CM3, MemMang/heap_4.c）
│   └── source/                 # 内核源文件
├── Libraries/                  # 标准外设库 + CMSIS
│   ├── CMSIS/                  # core_cm3、startup、system
│   └── STM32F10x_StdPeriph_Driver/  # 标准外设驱动
├── QT/1202hostcomputer/        # Qt 上位机源码
│   ├── main.cpp                # 入口 + QSS 加载
│   ├── mainwindow.h/.cpp       # 主窗口逻辑
│   ├── mainwindow.ui           # 界面布局
│   ├── hostcomputer.pro        # qmake 工程文件
│   ├── resources.qrc           # 资源文件
│   └── style.qss               # 界面样式表
├── .gitignore
├── st-template.uvprojx         # Keil MDK 工程
└── README.md
```

---

## 4. STM32 下位机详解

### 4.1 User 层

#### 4.1.1 `main.c`

**作用**：程序唯一入口，完成基础初始化后进入 FreeRTOS。

```c
int main()
{
    systick_init();                              // 初始化滴答定时器
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 中断分组：4位抢占优先级
    usart_init(115200);                          // 初始化 USART1（printf 用）
    freertos_start();                            // 进入 FreeRTOS
}
```

**函数说明**：

| 函数 | 作用 |
|------|------|
| `systick_init()` | 配置 SysTick 为 1ms 节拍，供 FreeRTOS 和延时使用 |
| `NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4)` | 全部 4 位用作抢占优先级（0~15），子优先级为 0 |
| `usart_init(115200)` | 初始化 USART1，波特率 115200，用于 printf 调试输出 |
| `freertos_start()` | 创建启动任务并启动调度器（见 4.2.1） |

> 注意：`main` 中调用的 `usart_init` 是 **USART1**，用于 printf 输出调试信息。上位机下发配置走的是 **USART3**。

#### 4.1.2 `stm32f10x_it.c`

**作用**：STM32 的中断服务函数模板，包含 Cortex-M3 异常处理函数。

**关键点**：
- `HardFault_Handler`、`MemManage_Handler`、`BusFault_Handler`、`UsageFault_Handler`：各种故障异常，内部都是死循环（调试时可在此打断点定位崩溃）。
- `SysTick_Handler`、`PendSV_Handler`、`SVC_Handler`：**被 FreeRTOS 接管**，实际实现分别在 `systick.c` 和 FreeRTOS 移植层的 `port.c` 中。本文件中这些函数被注释掉，避免重复定义。
- 本项目中 `SysTick_Handler` 的实际实现在 `Public/systick.c` 中（见 4.4.2），它调用了 FreeRTOS 的 `xPortSysTickHandler()`。

#### 4.1.3 `stm32f10x_conf.h`

**作用**：标准外设库的配置文件，集中包含所有外设驱动的头文件。

- 通过 `#include` 引入了 `adc/bkp/can/cec/crc/dac/dbgmcu/dma/exti/flash/fsmc/gpio/i2c/iwdg/pwr/rcc/rtc/sdio/spi/tim/usart/wwdg/misc` 等所有外设头文件。
- 提供 `assert_param` 宏：当定义 `USE_FULL_ASSERT` 时，参数检查失败会调用 `assert_failed` 报告文件名和行号；默认关闭（空操作）。

---

### 4.2 App 层（业务任务）

#### 4.2.1 `App/common/freeRTOS_task.c` / `freeRTOS_task.h`

**作用**：系统的启动模块，负责创建配置队列、初始化所有外设、创建所有任务。

**宏定义**：

| 宏 | 值 | 含义 |
|----|----|------|
| `START_TASK_NAME` | `"start_task"` | 启动任务名 |
| `START_TASK_STACK_DEPTH` | `128` | 启动任务栈深度（字） |
| `START_TASK_PRIORITY` | `5` | 启动任务优先级 |
| `USART3_MSG_LEN` | `200` | 队列消息项长度（字节），在 freeRTOS_task.h 中定义 |

**全局变量**：

| 变量 | 类型 | 作用 |
|------|------|------|
| `startHandler` | `TaskHandle_t` | 启动任务句柄 |
| `configQueuehandler` | `QueueHandle_t` | 配置消息队列句柄 |

**函数说明**：

| 函数 | 作用 |
|------|------|
| `start_task_fun(void* params)` | 启动任务函数，一次性初始化后自删除 |
| `freertos_start(void)` | 创建启动任务并启动调度器 |

**`start_task_fun` 详细逻辑**：

```c
taskENTER_CRITICAL();                       // 进入临界区（关中断，保护初始化过程）
configQueuehandler = xQueueCreate(5, USART3_MSG_LEN);  // 创建队列：5 个槽，每槽 200 字节
heartInit();                                // 心跳外设初始化（PC13 LED）
gatherInit();                               // 采集外设初始化（DHT11+ADC+雨滴）
configInit();                               // 配置外设初始化（EEPROM + USART3）
executeInit();                              // 执行外设初始化（LED + 蜂鸣器 + 阈值）
createHeartTask();                          // 创建心跳任务
createGatherTask();                         // 创建采集任务
createExecuteTask();                        // 创建执行任务
createConfigTask();                         // 创建配置任务
taskEXIT_CRITICAL();                        // 退出临界区
vTaskDelete(NULL);                          // 删除自己
```

> **关键设计**：`configInit()` 被放在 `executeInit()` **之前**，这样 `executeInit` 执行时，配置已经从 EEPROM 加载到 `g_config`，可以直接用来初始化阈值。

**`freertos_start` 详细逻辑**：

```c
xTaskCreate(start_task_fun, "start_task", 128, NULL, 5, &startHandler);
// 创建成功打印提示
vTaskStartScheduler();   // 启动调度器（此后不会返回）
```

---

#### 4.2.2 `App/common/GatherDataHandlerMemory.c` / `.h`

**作用**：采集数据的清洗（滤波）与转换（标定），是采集任务和执行任务之间的桥梁。

**结构体（在 .h 中定义）**：

```c
typedef struct GatherData {          // 采集原始数据
    u8 temp;                         // 温度（DHT11 原始值）
    u8 humi;                         // 湿度（DHT11 原始值）
    u16 smoke;                       // 烟雾（ADC 原始值 0~4095）
    u16 sunshine;                    // 光照（ADC 原始值 0~4095）
    u8 raidrop;                      // 雨滴（0=有水/漏水，1=无水）
} GatherData;

typedef struct GatherTargetData {    // 处理后的目标数据（语义相同，预留扩展）
    u8 temp;
    u8 humi;
    u16 smoke;
    u16 sunshine;
    u8 raidrop;
} GatherTargetData;
```

**全局变量**：

| 变量 | 类型 | 作用 |
|------|------|------|
| `times` | `int` | 温度异常连续计数 |
| `targetData` | `GatherTargetData` | 处理后的数据，供执行任务读取 |
| `heartState` | `extern int` | 心跳灯状态标志（定义在 heart_task.c） |

**函数说明**：

| 函数 | 参数 | 返回值 | 作用 |
|------|------|--------|------|
| `clearData(GatherData *data)` | 采集数据指针 | `u8`：0=数据有效，1=数据异常 | 数据清洗：温度 ≥166 视为异常，连续 10 次判定设备故障 |
| `processData(GatherData *data)` | 采集数据指针 | 无 | 数据标定转换，把原始值换算成 0~100 的百分比 |
| `dataHandler(GatherData *data)` | 采集数据指针 | 无 | 总入口：判空 → 清洗 → 转换 |

**`clearData` 逻辑**：
- 若 `data->temp >= 166`（DHT11 读失败时的异常值），`times++`；
- 连续 10 次异常 → `times=0`，`heartState=0`（心跳灯进入故障常亮态），返回 1；
- 若温度正常 → `times=0`，`heartState=1`（恢复正常闪烁），返回 0。

**`processData` 逻辑**（ADC 值 0~4095 映射到 0~100%）：
- `targetData.smoke = (data->smoke/40) > 100 ? 100 : (data->smoke/40)`；
- `targetData.sunshine = (100 - data->sunshine/40) > 100 ? 100 : (100 - data->sunshine/40)`（光照是反相：光强越高电压越低，取反让数值越大表示越亮）。

---

#### 4.2.3 `App/common/THdata.h`

**作用**：定义阈值配置结构体 `THData`，供执行任务判断告警。

**结构体**：

```c
typedef struct THData {
    u8  state;        // 四个功能开关位：bit0=lcd显示, bit1=告警, bit2=空调, bit3=窗帘
    u8  tempMax;      // 温度阈值上限
    u8  humiMax;      // 湿度阈值上限
    u16 smokeMax;     // 烟雾阈值上限
    u16 sunshineMax;  // 光照阈值上限
} THData;
```

> 该结构体的实际值在 `execute_task.c` 中从 EEPROM 加载的 `g_config` 拷贝而来。

---

#### 4.2.4 `App/heart/heart_task.c` / `.h`

**作用**：心跳任务，用 PC13 上的 LED 表示系统工作状态。

**宏定义**：

| 宏 | 值 | 含义 |
|----|----|------|
| `HEART_TASK_NAME` | `"heart_task"` | 任务名 |
| `HEART_TASK_STACK_DEPTH` | `128` | 栈深度 |
| `HEART_TASK_PRIORITY` | `5` | 优先级 |
| `LED` | `PCout(13)` | 心跳灯（位带操作，见 system.h） |

**全局变量**：

| 变量 | 类型 | 作用 |
|------|------|------|
| `heartHandler` | `TaskHandle_t` | 心跳任务句柄 |
| `heartState` | `int` | 1=正常闪烁，0=故障常亮 |

**函数说明**：

| 函数 | 作用 |
|------|------|
| `heartInit()` | 初始化 PC13 为推挽输出，默认不亮（置 1） |
| `start_heart_fun(void* params)` | 心跳任务：正常时每 1s 翻转 LED；故障时常亮 |
| `createHeartTask()` | 创建心跳任务 |

**设计思路**（来自源码注释）：
- 正常模式：每秒闪烁一次；
- 故障异常：灯常亮。
- 通过 `heartState` 标志切换，`heartState` 由 `clearData` 在检测到连续异常时置 0。

---

#### 4.2.5 `App/gather/gather_task.c` / `.h`

**作用**：采集任务，周期采集四路传感器数据，交给 `dataHandler` 处理。

**宏定义**：任务名/栈/优先级分别为 `"gather_task"` / `128` / `5`。

**全局变量**：`gatherHandler`（任务句柄）。

**函数说明**：

| 函数 | 作用 |
|------|------|
| `gatherInit()` | 初始化 DHT11、ADC3、雨滴传感器 |
| `start_gather_fun(void* params)` | 采集任务主循环 |
| `createGatherTask()` | 创建采集任务 |

**`start_gather_fun` 采集逻辑**（每 1s 一次）：

```c
DHT11_Read_Data(&data.temp, &data.humi);        // 温湿度
data.smoke = Get_ADC_Value(ADC_Channel_7, 5);   // 烟雾（ADC3 通道 7，采样 5 次平均）
data.sunshine = Get_ADC_Value(ADC_Channel_8, 5);// 光照（ADC3 通道 8，采样 5 次平均）
data.raidrop = RAIN_DATA;                        // 雨滴（0=有水，1=无水）
dataHandler(&data);                              // 清洗 + 转换
```

---

#### 4.2.6 `App/executer/execute_task.c` / `.h`

**作用**：执行任务，根据阈值判断是否告警，并控制 LED 和蜂鸣器。

**宏定义**：任务名/栈/优先级分别为 `"execute_task"` / `128` / `5`。

**全局变量**：

| 变量 | 类型 | 作用 |
|------|------|------|
| `executeHandler` | `TaskHandle_t` | 执行任务句柄 |
| `thData` | `THData` | 当前生效的阈值配置 |
| `targetData` | `extern GatherTargetData` | 采集到的实时数据 |

**函数说明**：

| 函数 | 作用 |
|------|------|
| `executeInit()` | 从 `g_config` 加载阈值到 `thData`，初始化 LED 和蜂鸣器 |
| `start_execute_fun(void* params)` | 执行任务主循环，按 state 位分发控制 |
| `createExecuteTask()` | 创建执行任务 |
| `showContrl()` | 显示控制（预留，后续用 lvgl 渲染 LCD） |
| `alarmContrl()` | 告警控制：阈值判断 + LED/蜂鸣器 |
| `airContrl()` | 空调控制（预留，红外发射） |
| `curtainContrl()` | 窗帘控制（预留，电机驱动） |

**`executeInit` 逻辑**：

```c
thData.state       = g_config.threshold.state;       // 从 EEPROM 配置拷贝阈值
thData.tempMax     = g_config.threshold.tempMax;
thData.humiMax     = g_config.threshold.humiMax;
thData.smokeMax    = g_config.threshold.smokeMax;
thData.sunshineMax = g_config.threshold.sunshineMax;
led_init();    // 8 路 LED
beep_init();   // 蜂鸣器
```

**`start_execute_fun` 逻辑**（每 500ms 一次）：

```c
u8 state = thData.state;
if (state & 0x01) showContrl();     // bit0：lcd 显示
if (state & 0x02) alarmContrl();    // bit1：告警
if (state & 0x04) airContrl();      // bit2：空调
if (state & 0x08) curtainContrl();  // bit3：窗帘
```

**`alarmContrl` 逻辑**：
- 温度超阈值 → `LED1=0`（点亮，低电平有效），否则 `LED1=1`；
- 湿度超阈值 → `LED2`；烟雾超阈值 → `LED3`；光照超阈值 → `LED4`；
- 雨滴 `raidrop==0`（检测到有水）→ `LED5=0`；
- 任一超阈值 → 蜂鸣器 `BEEP` 可响（当前代码注释掉了实际置 1，默认 `BEEP=0`）。

---

#### 4.2.7 `App/config/config_task.c` / `.h`

**作用**：配置任务，从 USART3 队列接收 JSON，解析并保存到 EEPROM。

**宏定义**：任务名/栈/优先级分别为 `"config_task"` / `256` / `5`。

**全局变量**：

| 变量 | 类型 | 作用 |
|------|------|------|
| `configHandler` | `TaskHandle_t` | 配置任务句柄 |
| `configQueuehandler` | `extern QueueHandle_t` | 队列句柄（定义在 freeRTOS_task.c） |

**函数说明**：

| 函数 | 作用 |
|------|------|
| `configInit()` | 初始化 EEPROM 并加载配置 + 打印配置 + 初始化 USART3 |
| `start_config_fun(void* params)` | 配置任务主循环：收队列 → 解析 → 存 EEPROM |
| `createConfigTask()` | 创建配置任务 |

**`configInit` 逻辑**：

```c
ConfigStore_Init();      // 初始化 EEPROM 并加载配置
ConfigStore_Print();     // 打印从 EEPROM 读到的配置
USART3_Init(115200);     // 初始化 USART3
```

**`start_config_fun` 逻辑**（阻塞等待队列）：

```c
char buff[USART3_MSG_LEN];   // 接收缓冲区（200 字节）
while (1) {
    BaseType_t res = xQueueReceive(configQueuehandler, buff, portMAX_DELAY);
    if (res == pdPASS) {
        u8 ret = ConfigStore_ParseAndSave(buff);   // 解析并保存
        printf("msg: %s\r\n", buff);
        if (ret == 0) printf("config saved ok\r\n");
        else          printf("config parse error: %d\r\n", ret);
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
}
```

---

#### 4.2.8 `App/config/config_store.c` / `.h`

**作用**：配置存储模块，负责配置的 EEPROM 读写、JSON 解析、默认值恢复。这是本项目配置持久化的核心。

**宏定义**：

| 宏 | 值 | 含义 |
|----|----|------|
| `CONFIG_STR_LEN` | `32` | 网络配置字符串最大长度（含结束符） |
| `CONFIG_MAGIC0` | `0x5A` | 配置魔数第 1 字节 |
| `CONFIG_MAGIC1` | `0xA5` | 配置魔数第 2 字节 |
| `CONFIG_MAGIC_ADDR` | `0x0` | 魔数在 EEPROM 的起始地址（占 0~1） |
| `CONFIG_DATA_ADDR` | `2` | 配置数据在 EEPROM 的起始地址（2~139） |
| `CONFIG_TOKEN_NUM` | `32` | jsmn 最大 token 数量 |

**结构体（在 .h 中定义）**：

```c
typedef struct {                    // 阈值配置（configtype=1）
    u8  state;                      // 功能开关位
    u8  tempMax;                    // 温度阈值
    u8  humiMax;                    // 湿度阈值
    u16 smokeMax;                   // 烟雾阈值
    u16 sunshineMax;                // 光照阈值
} ConfigThreshold;

typedef struct {                    // 网络配置（configtype=2）
    char backend_server[CONFIG_STR_LEN];  // 后台服务器
    char mqtt_server[CONFIG_STR_LEN];     // MQTT 服务器
    char wifi_username[CONFIG_STR_LEN];   // WiFi 用户名
    char wifi_ssid[CONFIG_STR_LEN];       // WiFi SSID
} ConfigNetwork;

typedef struct {                    // 完整配置
    u8 valid;                       // 1=有效（魔数二次校验）
    ConfigThreshold threshold;      // 阈值配置
    ConfigNetwork   network;        // 网络配置
} ConfigData;
```

**全局变量**：

| 变量 | 类型 | 作用 |
|------|------|------|
| `g_config` | `ConfigData` | 全局配置，任务中直接读取 |
| `s_tokens` | `static jsmntok_t[32]` | jsmn 解析 token 池 |

**EEPROM 布局**（AT24C02，256 字节）：

| EEPROM 地址 | 内容 |
|-------------|------|
| 0~1 | 魔数 `0x5A 0xA5` |
| 2~139 | `ConfigData` 结构体原始字节（`sizeof=138`） |
| 255 | 被 `AT24CXX_Check()` 占用（写 `0x36`） |

**函数说明**：

| 函数 | 参数 | 返回值 | 作用 |
|------|------|--------|------|
| `ConfigStore_Init()` | 无 | 无 | 初始化 IIC 并加载配置 |
| `ConfigStore_Load()` | 无 | 无 | 从 EEPROM 读配置，无效则写默认 |
| `ConfigStore_Save()` | 无 | 无 | 把 `g_config` 写回 EEPROM |
| `ConfigStore_Print()` | 无 | 无 | 打印当前配置（开机验证用） |
| `ConfigStore_ParseAndSave(const char *json)` | JSON 字符串 | `u8`：0=成功 | 解析 JSON 并保存 |

**`ConfigStore_Load` 逻辑**：
1. 读 EEPROM 地址 0~1 的魔数；
2. 魔数不等于 `0x5A 0xA5` → 首次上电/被擦除，调用 `ConfigStore_SetDefault()` 写默认值；
3. 魔数正确 → 读整个结构体，再校验 `valid==1`，否则恢复默认。

**`ConfigStore_ParseAndSave` 返回值约定**：
- `0`：成功；
- `1`：输入 JSON 为空指针；
- `2`：jsmn 解析失败（JSON 格式错误/ token 不够）；
- `3`：未知的 `configtype`。

**内部辅助函数（static）**：

| 函数 | 作用 |
|------|------|
| `ConfigStore_SetDefault()` | 恢复出厂默认配置 |
| `Config_FindValue(js, tokcount, key)` | 在 token 中查找键对应的值 token |
| `Config_GetUint(js, tokcount, key, def)` | 取无符号整数值（找不到返回 def） |
| `Config_GetStr(js, tokcount, key, out, outlen)` | 取字符串值（自动截断补 `\0`） |

---

#### 4.2.9 `App/config/jsmn.h`

**作用**：轻量级 JSON 解析库（jsmn，MIT 协议）。这是一个**单头文件库**，声明和实现都在 `.h` 中（`#ifndef JSMN_HEADER` 内是完整实现），因此**只能被一个 .c 文件 include 一次**，否则会重复定义符号。

**核心类型**：

```c
typedef enum {                       // JSON 类型
  JSMN_UNDEFINED = 0,
  JSMN_OBJECT = 1,                   // 对象 { }
  JSMN_ARRAY = 2,                    // 数组 [ ]
  JSMN_STRING = 3,                   // 字符串 "xxx"
  JSMN_PRIMITIVE = 4                 // 数字/布尔/null
} jsmntype_t;

typedef struct {                     // token 描述
  jsmntype_t type;                   // 类型
  int start;                         // 在 JSON 字符串中的起始位置
  int end;                           // 结束位置
  int size;                          // 子 token 数量
} jsmntok_t;

typedef struct {                     // 解析器
  unsigned int pos;                  // 当前位置
  unsigned int toknext;              // 下一个 token 索引
  int toksuper;                      // 父节点索引
} jsmn_parser;
```

**核心函数**：

| 函数 | 参数 | 返回值 | 作用 |
|------|------|--------|------|
| `jsmn_init(jsmn_parser*)` | 解析器指针 | 无 | 初始化解析器 |
| `jsmn_parse(parser, js, len, tokens, num_tokens)` | 解析器、JSON 串、长度、token 数组、token 数量 | `>=0`=token 数；`<0`=错误码 | 解析 JSON |

**错误码**：

| 值 | 宏 | 含义 |
|----|----|------|
| -1 | `JSMN_ERROR_NOMEM` | token 不够 |
| -2 | `JSMN_ERROR_INVAL` | JSON 字符串中有非法字符 |
| -3 | `JSMN_ERROR_PART` | JSON 不完整 |

---

### 4.3 Drivers 层（外设驱动）

#### 4.3.1 `usart.c` / `usart.h`（USART1 + printf 重定向）

**作用**：USART1 初始化 + 接收中断 + **printf 重定向**（这是调试输出的关键）。

**宏/变量**：

| 宏/变量 | 值/类型 | 含义 |
|---------|---------|------|
| `BUFF_LEN` | `200` | 接收缓冲区大小 |
| `RX_BUFF[BUFF_LEN]` | `u8[]` | 接收缓冲区 |
| `RX_LEN` | `u8` | 已接收长度 |
| `RX_FLAG` | `u8` | 接收完成标志 |

**函数说明**：

| 函数 | 作用 |
|------|------|
| `fputc(int ch, FILE *p)` | **printf 重定向**：把字符通过 USART1 发出 |
| `usart_init(u32 baudRate)` | 初始化 USART1（PA9 TX / PA10 RX） |
| `USART1_IRQHandler()` | USART1 接收中断，收到 `\n` 置完成标志 |

**`fputc` 关键作用**：

```c
int fputc(int ch, FILE *p) {
    USART_SendData(USART1, (u8)ch);        // 发送到 USART1
    while(USART_GetFlagStatus(USART1, USART_FLAG_TXE)==RESET);
    return ch;
}
```

> 这意味着项目中所有 `printf(...)` 的输出都会从 **USART1（PA9）** 发出。调试信息要看 USART1，不是 USART3。

**`USART1_IRQHandler`**：与 USART3 类似，但**没有剔除 `\r`**，只以 `0x0A`（`\n`）作为结束标志，收满后置 `RX_FLAG=1`。

---

#### 4.3.2 `usart3.c` / `usart3.h`（USART3 接收中断）

**作用**：USART3 初始化 + 接收中断，用于接收上位机下发的 JSON 配置。这是上位机通信的入口。

**宏/变量**：

| 宏/变量 | 值/类型 | 含义 |
|---------|---------|------|
| `USART3_BUFF_LEN` | `200` | 接收缓冲区大小 |
| `USART3_RX_BUFF[USART3_BUFF_LEN]` | `u8[]` | 接收缓冲区 |
| `USART3_RX_LEN` | `u16` | 已接收长度 |
| `USART3_RX_FLAG` | `u8` | 接收完成标志 |

**函数说明**：

| 函数 | 作用 |
|------|------|
| `USART3_Init(u32 bound)` | 初始化 USART3（部分重映射：TX=PC10，RX=PC11） |
| `USART3_IRQHandler()` | USART3 接收中断，收满 `\r\n` 帧后发队列 |

**`USART3_Init` 关键配置**：
- 时钟：GPIOC + AFIO（APB2）、USART3（APB1）；
- `GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, ENABLE)`：部分重映射，TX=PC10、RX=PC11；
- 8N1，无流控；
- NVIC：`USART3_IRQn`，抢占优先级 `5`，子优先级 `0`；
- 使能 RXNE 中断。

> **中断优先级说明**：FreeRTOS 的 `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`，只有抢占优先级 **≥5** 的中断才能安全调用 `xQueueSendToBackFromISR` 等 FromISR API。这里设为 5，正好是允许的临界值。

**`USART3_IRQHandler` 逻辑**：

1. 收到 `0x0A`（`\n`）判定一帧结束；
2. 若前一字节是 `0x0D`（`\r`），剔除它（`RX_LEN--`）；
3. 置 `RX_FLAG=1`；
4. 把数据 `memcpy` 到局部数组 `msg_buf[USART3_MSG_LEN]`，补 `'\0'`；
5. `xQueueSendToBackFromISR(configQueuehandler, msg_buf, ...)` **按值**发送到队列（不是发指针）；
6. 发送成功后清空 `RX_LEN/RX_FLAG`，`memset` 缓冲区；
7. `portYIELD_FROM_ISR` 触发任务切换。

> **关键设计**：队列项是 200 字节的字符数组，`xQueueSendToBackFromISR` 会把整段数据**复制进队列**，而不是复制指针。这样中断返回后，栈上的局部数组即使失效，队列里的数据依然完整。

---

#### 4.3.3 `adc.c` / `adc.h`（ADC3）

**作用**：ADC3 初始化 + 读取模拟量，用于烟雾、光照传感器。

**宏/函数**：

| 函数 | 参数 | 返回值 | 作用 |
|------|------|--------|------|
| `ADCx_Init()` | 无 | 无 | 初始化 ADC3（PF9/PF10 模拟输入） |
| `Get_ADC_Value(u8 ch, u8 times)` | `ch`=通道号，`times`=采样次数 | `u16`=平均值 | 读通道 ch 的 ADC 值（采样 times 次取平均） |

**`ADCx_Init` 关键配置**：
- 时钟：GPIOF + ADC3（APB2）；
- `RCC_ADCCLKConfig(RCC_PCLK2_Div6)`：ADC 时钟 = 72M/6 = 12MHz；
- PF9、PF10 配置为模拟输入（`GPIO_Mode_AIN`）；
- 独立模式、非扫描、单次转换、软件触发、右对齐；
- 校准流程：复位校准 → 等待 → 开始校准 → 等待。

**`Get_ADC_Value` 逻辑**：
- 配置规则通道（采样时间 239.5 周期，提高精度）；
- 循环 times 次：软件触发转换 → 等 EOC → 累加 → 延时 5ms；
- 返回 `temp_val/times`。

---

#### 4.3.4 `dht11.c` / `dht11.h`（DHT11 温湿度）

**作用**：DHT11 单总线温湿度传感器驱动。

**宏定义**：

| 宏 | 值 | 含义 |
|----|----|------|
| `DHT11` | `GPIO_Pin_8` | 数据引脚 PF8 |
| `GPIO_DHT11` | `GPIOF` | 端口 |
| `DHT11_DQ_IN` | `PFin(8)` | 输入（位带） |
| `DHT11_DQ_OUT` | `PFout(8)` | 输出（位带） |

**函数说明**：

| 函数 | 返回值 | 作用 |
|------|--------|------|
| `DHT11_Init()` | `u8`：0=成功 | 初始化 + 复位 + 检测 |
| `DHT11_Rst()` | 无 | 复位（拉低 20ms 再拉高） |
| `DHT11_Check()` | `u8`：0=存在 | 等待 DHT11 应答 |
| `DHT11_Read_Bit()` | `u8`：0/1 | 读 1 位 |
| `DHT11_Read_Byte()` | `u8` | 读 1 字节 |
| `DHT11_Read_Data(u8 *temp, u8 *humi)` | `u8`：0=正常 | 读一次温湿度 |
| `DHT11_IO_OUT()` | 无 | 配置为输出 |
| `DHT11_IO_IN()` | 无 | 配置为上拉输入 |

**`DHT11_Read_Data` 逻辑**：
- 读 5 字节：`buf[0]=湿度整数`、`buf[1]=湿度小数`、`buf[2]=温度整数`、`buf[3]=温度小数`、`buf[4]=校验和`；
- 校验：`buf[0]+buf[1]+buf[2]+buf[3] == buf[4]` 才有效；
- 有效则 `*humi=buf[0]`，`*temp=buf[2]`。

---

#### 4.3.5 `led.c` / `led.h`（8 路 LED）

**作用**：8 路 LED 控制，用于告警指示。

**宏定义**（位带操作）：

| 宏 | 含义 |
|----|------|
| `LED1~LED8` | `PFout(0)~PFout(7)`，对应 PF0~PF7 |

**函数**：`led_init()` 初始化 PF0~PF7 为推挽输出，默认全部熄灭（置 1，低电平点亮）。

---

#### 4.3.6 `beep.c` / `beep.h`（蜂鸣器）

**作用**：蜂鸣器控制。

**宏**：`BEEP` = `PBout(8)`（PB8）。

**函数**：`beep_init()` 初始化 PB8 为推挽输出。

---

#### 4.3.7 `rain.c` / `rain.h`（雨滴传感器）

**作用**：雨滴/漏水传感器输入。

**宏**：

| 宏 | 值 | 含义 |
|----|----|------|
| `RAIN_PORT` | `GPIOF` | 端口 |
| `RAIN_PIN` | `GPIO_Pin_11` | PF11 |
| `RAIN_DATA` | `PFin(11)` | 输入值（0=有水，1=无水） |

**函数**：`rain_init()` 初始化 PF11 为下拉输入。

---

#### 4.3.8 `24cxx.c` / `24cxx.h`（AT24C02 EEPROM）

**作用**：AT24C02 EEPROM 驱动，用于配置持久化存储。

**宏定义**：

| 宏 | 值 | 含义 |
|----|----|------|
| `AT24C01~AT24C256` | 127~32767 | 各型号 EEPROM 的容量（字节-1） |
| `EE_TYPE` | `AT24C02` | 本板使用 AT24C02（256 字节） |

**函数说明**：

| 函数 | 参数 | 返回值 | 作用 |
|------|------|--------|------|
| `AT24CXX_Init()` | 无 | 无 | 初始化 IIC |
| `AT24CXX_ReadOneByte(u16 ReadAddr)` | 读地址 | `u8` | 读 1 字节 |
| `AT24CXX_WriteOneByte(u16 WriteAddr, u8 DataToWrite)` | 写地址、数据 | 无 | 写 1 字节 |
| `AT24CXX_WriteLenByte(u16 WriteAddr, u32 DataToWrite, u8 Len)` | 地址、数据、长度 | 无 | 写 2/4 字节 |
| `AT24CXX_ReadLenByte(u16 ReadAddr, u8 Len)` | 地址、长度 | `u32` | 读 2/4 字节 |
| `AT24CXX_Write(u16 WriteAddr, u8 *pBuffer, u16 NumToWrite)` | 地址、缓冲、长度 | 无 | 写多字节 |
| `AT24CXX_Read(u16 ReadAddr, u8 *pBuffer, u16 NumToRead)` | 地址、缓冲、长度 | 无 | 读多字节 |
| `AT24CXX_Check()` | 无 | `u8`：0=正常 | 检测器件 |

> **写速度注意**：`AT24CXX_WriteOneByte` 每字节调用 `delay_ms(10)`，写 138 字节约需 1.4 秒，会阻塞调用任务。

---

### 4.4 Public 层（公共库）

#### 4.4.1 `system.h`（位带操作）

**作用**：提供 GPIO 位带操作宏，实现对单个 IO 口的原子读写。

**核心宏**：

```c
#define BITBAND(addr, bitnum) ((addr & 0xF0000000)+0x2000000+((addr&0xFFFFF)<<5)+(bitnum<<2))
#define BIT_ADDR(addr, bitnum) MEM_ADDR(BITBAND(addr, bitnum))
#define PAin(n) BIT_ADDR(GPIOA_IDR_Addr,n)   // 输入
#define PBout(n) BIT_ADDR(GPIOB_ODR_Addr,n)  // 输出
// ... 其余端口同理（PFin / PFout / PCin / PCout 等）
```

> 位带操作让读写单个 GPIO 变成一次内存访问，比 `GPIO_SetBits/ResetBits` 更高效，且天然原子，适合在中断和任务间共享。

#### 4.4.2 `systick.c` / `systick.h`（滴答定时器 + 延时）

**作用**：SysTick 定时器初始化，作为 FreeRTOS 心跳源，并提供延时函数。

**函数说明**：

| 函数 | 参数 | 作用 |
|------|------|------|
| `SysTick_Handler()` | 无 | SysTick 中断，转调 `xPortSysTickHandler()` |
| `systick_init()` | 无 | 初始化 SysTick 为 1ms 节拍 |
| `delay_us(u32 nus)` | 微秒数 | 微秒延时（不切换任务） |
| `delay_ms(u32 nms)` | 毫秒数 | 毫秒延时（封装 vTaskDelay，可切换任务） |
| `delay_xms(u32 nms)` | 毫秒数 | 毫秒延时（不切换任务） |

**`systick_init` 关键**：
- `fac_us = SystemCoreClock/1000000`（72MHz → 72，用于 us 延时换算）；
- `reload = SystemCoreClock/configTICK_RATE_HZ`（configTICK_RATE_HZ=1000 → 72000，1ms 中断一次）；
- 开启 SysTick 中断和使能。

**`SysTick_Handler` 关键**：

```c
if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    xPortSysTickHandler();   // 调度器已启动才传递心跳
```

**`delay_ms` 关键**：调度器已启动且延时 ≥ 1 节拍时用 `vTaskDelay`（会切换任务），剩余不足 1ms 的部分用 `delay_us` 补齐。

#### 4.4.3 `iic.c` / `iic.h`（软件模拟 IIC）

**作用**：用 GPIO 软件模拟 IIC 时序，供 AT24C02 使用。

**引脚**：SCL=PB6，SDA=PB7。

**函数说明**：

| 函数 | 作用 |
|------|------|
| `IIC_Init()` | 初始化 SCL/SDA 为推挽输出 |
| `IIC_Start()` | 起始信号（SCL 高时 SDA 高→低） |
| `IIC_Stop()` | 停止信号（SCL 高时 SDA 低→高） |
| `IIC_Wait_Ack()` | 等待应答（返回 1=失败，0=成功） |
| `IIC_Ack()` | 发送 ACK |
| `IIC_NAck()` | 发送 NACK |
| `IIC_Send_Byte(u8 txd)` | 发送 1 字节（高位在前） |
| `IIC_Read_Byte(u8 ack)` | 读 1 字节，`ack=1` 发 ACK，`ack=0` 发 NACK |
| `SDA_OUT()` / `SDA_IN()` | SDA 输出/输入模式切换 |

---

### 4.5 FreeRTOS 配置（`FreeRTOS/include/FreeRTOSConfig.h`）

**作用**：FreeRTOS 的全部配置项，决定了内核行为和资源。

**关键配置项**：

| 宏 | 值 | 含义 |
|----|----|------|
| `configUSE_PREEMPTION` | 1 | 抢占式调度 |
| `configCPU_CLOCK_HZ` | `SystemCoreClock`（72MHz） | CPU 主频 |
| `configTICK_RATE_HZ` | 1000 | 节拍频率 1kHz（1ms） |
| `configMAX_PRIORITIES` | 32 | 最大优先级数 |
| `configMINIMAL_STACK_SIZE` | 128 | 空闲任务栈（字） |
| `configTOTAL_HEAP_SIZE` | `10*1024`（10KB） | FreeRTOS 堆大小 |
| `configUSE_TIMERS` | 1 | 使能软件定时器 |
| `configSUPPORT_DYNAMIC_ALLOCATION` | 1 | 动态内存分配 |
| `configLIBRARY_LOWEST_INTERRUPT_PRIORITY` | 15 | 中断最低优先级 |
| `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` | 5 | FreeRTOS 可管理的中断优先级上限 |
| `configPRIO_BITS` | 4 | 优先级位数 |
| `INCLUDE_vTaskDelay` | 1 | 使能 vTaskDelay |
| `configASSERT` | 打印错误 | 断言回调 |

> **中断优先级换算**：`configMAX_SYSCALL_INTERRUPT_PRIORITY = 5 << 4 = 0x50`。配合 `NVIC_PriorityGroup_4`，只有抢占优先级 ≥5 的中断才能调用 FreeRTOS 的 FromISR API。

---

### 4.6 Libraries 层（标准外设库）

- **CMSIS**：`core_cm3.c/.h`（Cortex-M3 内核）、`startup_stm32f10x_hd.s`（启动文件）、`system_stm32f10x.c`（时钟配置）、`stm32f10x.h`（寄存器定义）。
- **STM32F10x_StdPeriph_Driver**：标准外设驱动（GPIO、USART、ADC、IIC、RCC 等）。

> 这两层是 ST 官方提供的库，本项目的业务代码不直接修改它们。

---

## 5. Qt 上位机详解

### 5.1 `hostcomputer.pro`（qmake 工程文件）

**作用**：定义 Qt 工程的模块、源文件、资源文件。

```qmake
QT += widgets core serialport     # 使用 widgets、core、serialport 模块
CONFIG += c++17                  # 使用 C++17 标准
SOURCES += main.cpp mainwindow.cpp
HEADERS += mainwindow.h
FORMS += mainwindow.ui
RESOURCES += resources.qrc
```

> 关键点：`serialport` 模块是串口通信的核心依赖。

### 5.2 `main.cpp`（入口）

**作用**：程序入口，加载 QSS 样式表并显示主窗口。

```cpp
int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    QFile qssFile(":/style.qss");          // 从资源读取样式表
    if (qssFile.open(QFile::ReadOnly | QFile::Text)) {
        a.setStyleSheet(qssFile.readAll()); // 全局应用 QSS
        qssFile.close();
    }
    MainWindow w;
    w.show();
    return a.exec();
}
```

**要点**：
- `:/style.qss` 是资源路径（通过 `resources.qrc` 映射）；
- 加载失败会 `qDebug()` 输出错误，但程序继续运行。

### 5.3 `mainwindow.h`（主窗口类声明）

**作用**：声明 `MainWindow` 类。

**成员**：

| 成员 | 类型 | 作用 |
|------|------|------|
| `ui` | `Ui::MainWindow *` | UI 对象指针 |
| `serial` | `QSerialPort *` | 串口对象 |

**槽函数（private slots）**：

| 槽 | 触发 | 作用 |
|----|------|------|
| `refreshPorts()` | 刷新按钮 | 扫描并列出可用串口 |
| `openOrClosePort()` | 连接按钮 | 打开/关闭串口 |
| `onClearThreshold()` | 清空按钮 | 清空阈值输入框和复选框 |
| `onSendThreshold()` | 阈值下发按钮 | 下发阈值配置 JSON |
| `onSendNetwork()` | 网络下发按钮 | 下发网络配置 JSON |

**私有函数**：

| 函数 | 作用 |
|------|------|
| `sendJsonData(const QJsonObject &jsonObj)` | 把 JSON 对象序列化后写入串口 |

### 5.4 `mainwindow.cpp`（主窗口逻辑）

**作用**：主窗口全部业务逻辑实现。

#### 5.4.1 构造函数 `MainWindow(QWidget *parent)`

- 加载 UI；
- 创建 `QSerialPort`；
- 设置波特率默认 115200、数据位默认 8；
- 给 4 个 `QLineEdit`（温度/湿度/光照/烟雾）设置 `QIntValidator(0, 9999)`，限制只能输入 0~9999 数字；
- 调用 `refreshPorts()` 刷新串口；
- 用 `connect` 连接 6 个按钮的 `clicked` 信号到对应槽函数。

#### 5.4.2 `refreshPorts()`

- 清空端口下拉框；
- 用 `QSerialPortInfo::availablePorts()` 获取所有可用串口；
- 添加到 `cbPortName`，显示名称为 `端口号-描述`，实际数据存端口号。

#### 5.4.3 `openOrClosePort()`

- 若串口已打开 → 关闭，按钮文字改回"连接"；
- 否则 → 读取下拉框的端口名、波特率、数据位，配置串口（默认无校验、1 停止位）；
- `open(QIODevice::ReadWrite)` 成功则按钮文字改"断开"，失败弹错误框。

#### 5.4.4 `onClearThreshold()`

清空 4 个阈值输入框，取消 4 个复选框（lcd、告警、空调、窗帘）勾选。

#### 5.4.5 `onSendThreshold()`

1. 计算 `state` 位：窗帘→bit3(8)、空调→bit2(4)、告警→bit1(2)、lcd→bit0(1)；
2. 构造 JSON：
   ```json
   {
     "configtype": 1,
     "state": 15,
     "temperature": 80,
     "humidity": 80,
     "light": 80,
     "smoke": 80
   }
   ```
3. 调用 `sendJsonData(jsonObj)`。

#### 5.4.6 `onSendNetwork()`

构造 JSON（configtype=2）：
```json
{
  "configtype": 2,
  "backend_server": "...",
  "mqtt_server": "...",
  "wifi_username": "...",
  "wifi_ssid": "..."
}
```

#### 5.4.7 `sendJsonData(const QJsonObject &jsonObj)`

- 检查串口是否打开，未打开弹警告；
- `QJsonDocument doc(jsonObj)` 把对象转文档；
- `doc.toJson(QJsonDocument::Compact)` 转紧凑格式（无空格），再加 `"\r\n"` 结尾；
- `serial->write(data)` 发送；
- 在 `teDebug` 调试框显示发送内容。

> **协议关键**：发送的 JSON 以 `\r\n` 结尾，正好对应下位机 USART3 以 `\r\n` 作为一帧结束的判定。

### 5.5 `mainwindow.ui`（界面布局）

**作用**：定义主窗口的控件布局。

**控件清单**：

| 控件名 | 类型 | 作用 |
|--------|------|------|
| `cbPortName` | QComboBox | 串口端口选择 |
| `cbBaudRate` | QComboBox | 波特率（9600/115200/460800/921600） |
| `cbDataBits` | QComboBox | 数据位（5/6/7/8） |
| `cbParity` | QComboBox | 校验位（None/Even/Odd） |
| `cbStopBits` | QComboBox | 停止位（1/1.5/2） |
| `btnRefresh` | QPushButton | 刷新 |
| `btnConnect` | QPushButton | 连接/断开 |
| `tabThreshold` | QWidget | 阈值配置选项卡 |
| `chkLcd/chkAlarm/chkAc/chkCurtain` | QCheckBox | 功能开关（lcd/告警/空调/窗帘） |
| `leTemp/leHumidity/leLight/leSmoke` | QLineEdit | 阈值输入（温度/湿度/光照/烟雾） |
| `btnClear` | QPushButton | 清空 |
| `btnSendThreshold` | QPushButton | 下发阈值 |
| `tabNetwork` | QWidget | 网络配置选项卡 |
| `leBackendServer/leMqttServer/leWifiUser/leWifiSsid` | QLineEdit | 网络配置输入 |
| `btnSendNetwork` | QPushButton | 下发网络 |
| `teDebug` | QTextEdit | 状态调试（只读） |

### 5.6 `resources.qrc`（资源文件）

**作用**：把 `style.qss` 打包进 Qt 资源系统，路径前缀为 `/`，因此访问路径为 `:/style.qss`。

### 5.7 `style.qss`（样式表）

**作用**：全局界面样式（QSS），本项目当前使用"温暖奶油蜜桃"或"清透薄荷"风格（可替换），统一美化 QWidget/QLabel/QLineEdit/QPushButton/QTabWidget/QGroupBox/QCheckBox/QTextEdit/QScrollBar 等控件。

---

## 6. 数据结构汇总

| 结构体 | 定义位置 | 字段 | 用途 |
|--------|----------|------|------|
| `THData` | `App/common/THdata.h` | `state, tempMax, humiMax, smokeMax, sunshineMax` | 生效的阈值配置 |
| `GatherData` | `App/common/GatherDataHandlerMemory.h` | `temp, humi, smoke, sunshine, raidrop` | 采集原始数据 |
| `GatherTargetData` | `App/common/GatherDataHandlerMemory.h` | 同上 | 处理后的数据 |
| `ConfigThreshold` | `App/config/config_store.h` | `state, tempMax, humiMax, smokeMax, sunshineMax` | EEPROM 中的阈值配置 |
| `ConfigNetwork` | `App/config/config_store.h` | `backend_server, mqtt_server, wifi_username, wifi_ssid` | EEPROM 中的网络配置 |
| `ConfigData` | `App/config/config_store.h` | `valid, threshold, network` | 完整配置（存 EEPROM） |
| `jsmntok_t` | `App/config/jsmn.h` | `type, start, end, size` | JSON 解析 token |
| `jsmn_parser` | `App/config/jsmn.h` | `pos, toknext, toksuper` | JSON 解析器 |

---

## 7. 通信协议（JSON 格式）

上位机通过 USART3 以 `Compact JSON + "\r\n"` 格式下发配置，下位机用 jsmn 解析。用 `configtype` 字段区分配置类型。

### 7.1 阈值配置（`configtype = 1`）

```json
{"configtype":1,"state":15,"temperature":80,"humidity":80,"light":80,"smoke":80}
```

| 字段 | 类型 | 含义 |
|------|------|------|
| `configtype` | int | 配置类型 = 1 |
| `state` | int | 功能开关位（bit0=lcd, bit1=告警, bit2=空调, bit3=窗帘） |
| `temperature` | int | 温度阈值 |
| `humidity` | int | 湿度阈值 |
| `light` | int | 光照阈值 |
| `smoke` | int | 烟雾阈值 |

### 7.2 网络配置（`configtype = 2`）

```json
{"configtype":2,"backend_server":"192.168.1.100","mqtt_server":"192.168.1.100","wifi_username":"","wifi_ssid":"CMCC"}
```

| 字段 | 类型 | 含义 |
|------|------|------|
| `configtype` | int | 配置类型 = 2 |
| `backend_server` | string | 后台服务器 |
| `mqtt_server` | string | MQTT 服务器 |
| `wifi_username` | string | WiFi 用户名 |
| `wifi_ssid` | string | WiFi SSID |

### 7.3 字段映射关系（Qt ↔ STM32）

| Qt 控件 | JSON 字段 | STM32 结构体字段 |
|---------|-----------|------------------|
| `chkLcd/chkAlarm/chkAc/chkCurtain` | `state` | `ConfigThreshold.state` |
| `leTemp` | `temperature` | `ConfigThreshold.tempMax` |
| `leHumidity` | `humidity` | `ConfigThreshold.humiMax` |
| `leLight` | `light` | `ConfigThreshold.sunshineMax` |
| `leSmoke` | `smoke` | `ConfigThreshold.smokeMax` |
| `leBackendServer` | `backend_server` | `ConfigNetwork.backend_server` |
| `leMqttServer` | `mqtt_server` | `ConfigNetwork.mqtt_server` |
| `leWifiUser` | `wifi_username` | `ConfigNetwork.wifi_username` |
| `leWifiSsid` | `wifi_ssid` | `ConfigNetwork.wifi_ssid` |

> **注意字段名不一致**：Qt 用 `light` 表示光照，STM32 结构体用 `sunshineMax`；Qt 用 `temperature`，STM32 用 `tempMax`。解析时靠 `Config_GetUint(..., "light", ...)` 显式指定 key 完成映射。

---

## 8. 常见问题与注意事项

1. **printf 输出在哪看**：所有 `printf` 走 USART1（PA9），配置下发走 USART3（PC10/PC11），两个串口分开接。
2. **配置存不住的排查**：确认 `CONFIG_MAGIC_ADDR` 为 0（不能与数据区 2~139 重叠），否则每次开机都判定无效、恢复默认。
3. **中断优先级**：USART3 抢占优先级必须 ≥5 才能调用 `xQueueSendToBackFromISR`。
4. **jsmn.h 只能 include 一次**：它是单头文件库，只在 `config_store.c` 中 include，其他文件不要再 include，否则链接报重复定义。
5. **EEPROM 写耗时**：写 138 字节约 1.4 秒，会阻塞 config 任务，低频下发可接受。
