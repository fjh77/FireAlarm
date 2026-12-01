<div align="center">

# 🔥 储藏室防火监测系统

**一块 STM32F103C8T6 · 四路传感器 · 一块 OLED · 一路 WiFi**

从「感知」到「上云」再到「联动灭火」，把物联网的全链路亲手跑通一遍。

![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6-0B7285)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS%20%7C%20CMSIS--RTOS%20v2-1864AB)
![Sensor](https://img.shields.io/badge/Sensor-DHT11%20%2F%20MQ--2%20%2F%20MQ--135%20%2F%20Flame-2B8A3E)
![Cloud](https://img.shields.io/badge/Cloud-OneNET%20MQTT-7048E8)
![IDE](https://img.shields.io/badge/IDE-Keil%20MDK%20%2B%20CubeMX-C92A2A)
![License](https://img.shields.io/badge/License-MIT-495057)

</div>

---

## 这是什么

一个**可以直接照做**的嵌入式物联网小系统：

> 储藏室里放一个节点，它每隔 2 秒读一次**温度、湿度、烟雾浓度、火焰**；
> 数据在本地 OLED 上滚动显示，超阈值就亮灯、鸣笛、自动开排风扇、开喷淋泵；
> 同时通过 ESP-01S 把这 11 项数据推上 OneNET 云平台，手机网页能看到曲线，也能反过来远程点一下「排风」。

它不是玩具级的「点个灯」，而是**完整闭环**：传感器时序 → 数据判定 → 执行器联动 → 无线通信 → 云端下发 → 掉线重连 → 参数掉电保存。

---

## 三分钟看懂整个系统

```mermaid
flowchart LR
    subgraph 感知层
        A1[DHT11<br/>温度·湿度]
        A2[MQ-2<br/>烟雾·可燃气体]
        A3[MQ-135<br/>空气质量]
        A4[红外火焰<br/>YX55694]
    end

    subgraph 边缘层["边缘层 · STM32F103C8T6 + FreeRTOS"]
        B1[采集与滤波]
        B2[阈值判定<br/>连续3次去抖]
        B3[OLED 五页 UI]
        B4[执行器联动]
    end

    subgraph 网络层
        C1[ESP-01S<br/>WiFi · MQTT]
    end

    subgraph 平台层
        D1[OneNET<br/>数据流 · 物模型]
    end

    subgraph 应用层
        E1[手机 / Web 面板]
        E2[MQTT.fx 调试]
    end

    A1 & A2 & A3 & A4 --> B1 --> B2
    B2 --> B3
    B2 --> B4
    B2 --> C1 --> D1 --> E1
    E1 -. 下发命令 .-> D1 -.-> C1 -.-> B4
    E2 <-.-> D1
```

**一句话分工**：传感器负责「看见」，STM32 负责「判断」，ESP-01S 负责「说话」，OneNET 负责「记住」，OLED 和网页负责「给人看」。

---

## 四个亮点

| 亮点 | 说明 |
| :-- | :-- |
| **① 时序不靠 `HAL_Delay`** | DHT11 单总线要求微秒级精度，驱动改用 **DWT 周期计数器** 计时并在关键段关中断，彻底避开 FreeRTOS 抢占导致的读取失败 |
| **② 误报做了去抖** | 烟雾必须**连续 3 次**（约 6 秒）超阈值才判定报警，避免打火机一晃、有人抽烟就狂响 |
| **③ 手动优先，不会打架** | 手动开过水泵后，自动逻辑不再抢控制权；报警全部解除后自动交还，避免「人按了关，程序又打开」的拉锯 |
| **④ 阈值掉电不丢** | 阈值存在 Flash 最后一页（`0x0800FC00`），带 `SAV1` 魔数 + 异或校验；**停手 2 秒才写**，保护 Flash 寿命 |

---

## 硬件清单

| # | 器件 | 型号 / 规格 | 数量 | 参考价 | 作用 |
| :-: | :-- | :-- | :-: | :-: | :-- |
| 1 | 主控 | STM32F103C8T6 最小系统板 | 1 | ¥12 | 采集、判定、控制 |
| 2 | 温湿度 | DHT11 模块（带 10k 上拉） | 1 | ¥5 | 温度 0~50℃ / 湿度 20~90%RH |
| 3 | 烟雾 | MQ-2 模块（AO 输出） | 1 | ¥8 | 液化气、丙烷、烟雾 |
| 4 | 空气质量 | MQ-135 模块 | 1 | ¥12 | 氨气、硫化物、烟气趋势 |
| 5 | 火焰 | YX55694 红外火焰模块 | 1 | ¥3 | 760~1100 nm 明火 |
| 6 | 显示 | 0.96" OLED，SSD1306，I²C | 1 | ¥10 | 五页本地界面 |
| 7 | 联网 | ESP-01S（ESP8266，AT 固件） | 1 | ¥10 | WiFi + MQTT |
| 8 | 执行 | 5V 继电器模块 ×2 | 2 | ¥8 | 排风扇 / 喷淋泵 |
| 9 | 提示 | 有源蜂鸣器 + LED ×2 | 1+2 | ¥3 | 声光报警 |
| 10 | 输入 | 轻触按键 ×4 | 4 | ¥2 | 翻页 / 选择 / 加减 |
| 11 | 电源 | 5V/2A 适配器 + AMS1117-3.3 | 1 | ¥10 | 传感器加热丝很吃电流 |

> ⚠️ **供电提醒**：MQ-2 与 MQ-135 的加热丝各约 150 mA，两个继电器吸合约 140 mA。**不要用 ST-Link 的 3.3V 给整板供电**，务必用独立 5V 电源，否则会出现「一开继电器就复位」的假故障。

---

## 接线表

| 功能 | 器件引脚 | STM32 引脚 | 配置 | 备注 |
| :-- | :-- | :-- | :-- | :-- |
| 温湿度数据 | DHT11 DATA | **PA7** | 开漏输出 + 上拉 | 单总线，需 4.7k~10k 上拉 |
| 烟雾模拟量 | MQ-2 AO | **PA1** | ADC1_IN1，DMA | 0~3.3V，12 bit |
| 火焰数字量 | 火焰 DO | **PA3** | 输入 + 上拉 | **检测到火焰输出低电平** |
| OLED 时钟 | SCL | **PB6** | I²C1 | 4.7k 上拉 |
| OLED 数据 | SDA | **PB7** | I²C1 | 4.7k 上拉 |
| ESP 发送 | ESP RX | **PA9** | USART1_TX | 115200 8N1 |
| ESP 接收 | ESP TX | **PA10** | USART1_RX | DMA 循环接收 |
| 按键 1~4 | KEY1~4 | **PB12~PB15** | 输入 + 上拉 | 低电平有效 |
| 温湿度报警灯 | LED1 | **PA8** | 推挽输出 | 高电平点亮 |
| 烟雾报警灯 | LED2 | **PA4** | 推挽输出 | 高电平点亮 |
| 蜂鸣器 | BUZZER | **PA11** | 推挽输出 | 经 S8050 三极管驱动 |
| 继电器 1（排风） | IN1 | **PA15** | 推挽输出 | 上电默认断开 |
| 继电器 2（喷淋） | IN2 | **PA12** | 推挽输出 | 上电默认断开 |
| MQ-135（扩展） | AO | **PA0** | ADC1_IN0 | 需在 CubeMX 中额外启用 |

> ESP-01S 的 **TX 接 PA10、RX 接 PA9**（交叉），且必须**单独 3.3V 供电**（峰值电流 300 mA），串一个 100 µF 电容更稳。

---

## 快速开始

### 第 1 步：拿到代码

```bash
git clone https://github.com/fjh77/stm32-storage-fire-guard.git
```

### 第 2 步：改三处配置

打开 `firmware/app/ONENET.h`，把下面四项换成你自己的：

```c
#define ONENET_WIFI_SSID   "你的WiFi名"      // 只支持 2.4G，不支持 5G
#define ONENET_WIFI_PWD    "你的WiFi密码"
#define ONENET_MQTT_USER   "产品ID"          // OneNET 控制台 → 产品概览
#define ONENET_MQTT_PASS   "鉴权信息"        // 设备详情里的 Authinfo
```

同时把 `ONENET.c` 里两处写死的 `$sys/EAE3i54VYN/dev1_DHT11/...` 换成你的 **产品 ID / 设备名**。

### 第 3 步：编译烧录

1. 用 Keil MDK 打开 `firmware/MDK-ARM/ESP8266.uvprojx`
2. `F7` 编译 → `F8` 下载
3. 上电后 OLED 第一页应出现 `Data  W:Y N:N`，几秒后变成 `N:Y`

> `W` = WiFi 是否连上，`N` = OneNET 是否连上。两个都变 `Y`，说明上云成功。

---

## 目录结构

```
stm32-storage-fire-guard/
├── README.md                  ← 你在这里
├── docs/
│   ├── 01-硬件清单与接线.md     引脚为什么这么分
│   ├── 02-快速上手.md          CubeMX 工程配置逐项对照
│   ├── 03-代码架构与任务划分.md   5 个任务、2 个队列怎么配合
│   ├── 04-OneNET云端接入.md    Topic、JSON、下发与回执
│   ├── 05-传感器原理与标定.md    四种传感器的物理机理与实测数据
│   └── 06-踩坑手册.md          10 个真实故障的根因与解法
└── firmware/
    ├── BSP/                   板级驱动（只依赖 HAL）
    │   ├── dht11.c/h          单总线 + DWT 微秒延时
    │   ├── mq2.c/h            ADC + DMA 连续采样
    │   ├── fire.c/h           火焰 DO 读取
    │   ├── oled.c/h           SSD1306 显存驱动
    │   └── esp01s.c/h         AT 指令 + DMA 接收
    ├── app/                   应用逻辑（不碰寄存器）
    │   ├── actions.c/h        报警判定与继电器联动
    │   ├── cmd.c/h            下行命令解析
    │   ├── cfg.c/h            阈值 Flash 持久化
    │   ├── onenet.c/h         MQTT 上报与订阅
    │   └── ui.c/h             OLED 五页界面
    └── MDK-ARM/               Keil 工程
```

**分层原则**：`BSP` 只关心「怎么读到数」，`app` 只关心「读到数之后干什么」。换一个传感器，改 BSP 即可，上层一行不动。

---

## 屏幕上有什么

| 页 | 名称 | 显示内容 | 按键能做什么 |
| :-: | :-- | :-- | :-- |
| 1 | Data | 温度、湿度、MQ2 等级、火焰状态、WiFi/云连接状态 | 无 |
| 2 | Value | 三个当前报警阈值（只读） | 无 |
| 3 | Setting | 温度上限 28℃ / 湿度下限 30% / 烟雾阈值 2.0V | KEY2 选行，KEY3/KEY4 加减 |
| 4 | Control | 排风扇、喷淋泵的手动开关 | KEY2 选行，KEY3 开，KEY4 关 |
| 5 | Alarm | 三路报警的实时状态 | KEY2 静音蜂鸣器 |

按键分工固定：**KEY1 翻页 · KEY2 选择 · KEY3 加/开 · KEY4 减/关**。

---

## 文档

| 文档 | 适合谁看 |
| :-- | :-- |
| [01 硬件清单与接线](docs/01-硬件清单与接线.md) | 手上只有元件、还没画图的人 |
| [02 快速上手](docs/02-快速上手.md) | 第一次用 CubeMX + Keil 建工程的人 |
| [03 代码架构与任务划分](docs/03-代码架构与任务划分.md) | 想搞懂「为什么要分 5 个任务」的人 |
| [04 OneNET 云端接入](docs/04-OneNET云端接入.md) | 卡在 MQTT 连不上、收不到下行的人 |
| [05 传感器原理与标定](docs/05-传感器原理与标定.md) | 要写报告、要答辩、要讲清原理的人 |
| [06 踩坑手册](docs/06-踩坑手册.md) | 已经烧进去但行为不对的人 |

---

## 常见问题

<details>
<summary><b>DHT11 一直返回超时 / 校验错</b></summary>

九成是时序被打断。确认三件事：① 数据线有 4.7k~10k 上拉；② 读取函数里那段 `__disable_irq()` 没被删；③ 采样周期 ≥ 1 秒（DHT11 硬件限制，读太快必然失败）。
</details>

<details>
<summary><b>ESP-01S 一直连不上 WiFi</b></summary>

依次排查：① WiFi 必须是 **2.4 GHz**；② 供电是否 3.3V/≥500 mA（用 USB-TTL 的 3.3V 引脚通常不够）；③ 先用串口助手手动发 `AT+CWJAP="ssid","pwd"`，看到 `WIFI GOT IP` 再回代码里找问题。
</details>

<details>
<summary><b>OLED 花屏 / 只亮一半</b></summary>

多数是 I²C 地址不对：0.96" SSD1306 常见地址是 `0x78`（7 位 0x3C），少数模块是 `0x7A`。改 `oled.c` 里的 `OLED_ADDRESS` 宏即可。
</details>

<details>
<summary><b>继电器一吸合，单片机就复位</b></summary>

电源带不动。继电器线圈吸合瞬间拉低 5V 母线，AMS1117 输出跌落触发 BOR。给继电器线圈两端并一个续流二极管，或换成独立 5V 供电 + 光耦隔离模块。
</details>

---

## 许可

本项目采用 [MIT License](LICENSE)。代码可自由用于学习、课设、毕设与商业项目，唯一要求是保留版权声明。

如果这个项目帮你少熬了两个晚上，点个 ⭐ 就是最好的回报。
