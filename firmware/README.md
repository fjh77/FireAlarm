# firmware · 固件说明

## 一、这里放的是什么

仓库收录的是本工程的**精读版源码**——逻辑与原工程一致，注释补全，并去掉了两类「读起来没有价值」的内容：

- ST 官方 HAL / CMSIS / FreeRTOS 源码（`Drivers/`、`Middlewares/`，约 3 万行）
- OLED 的 236 行纯字模数组（`oledfont.h`）

`Core/`（CubeMX 生成的初始化代码）也不入库，因为它会随 CubeMX 版本变化。按下面的步骤重新生成即可。

## 二、已收录的模块

| 文件 | 行数 | 作用 | 关键点 |
| :-- | :-: | :-- | :-- |
| `BSP/dht11.c` | 97 | 单总线时序 | DWT 微秒延时 + 关键段关中断 |
| `BSP/mq2.c` | 21 | ADC1 + DMA 采样 | 后台连续转换，主循环直读 |
| `BSP/fire.c` | 13 | 火焰 DO 读取 | 低电平有效，取反 |
| `app/actions.c` | 148 | 报警判定与联动 | 连续 3 次去抖、手动优先、静音不灭灯 |
| `app/cfg.c` | 101 | 阈值持久化 | 魔数 + 异或校验 + 延迟 2s 写入 |

对应头文件 `dht11.h`、`mq2.h`、`fire.h`、`actions.h`、`cfg.h` 一并收录。

未收录但文档已完整说明的模块：

| 模块 | 文档章节 |
| :-- | :-- |
| `BSP/oled.c` + `BSP/oledfont.h` | 只需标准 SSD1306 I²C 驱动，字模用任意取模软件生成 |
| `BSP/esp01s.c` | [04 · OneNET 云端接入](../docs/04-OneNET云端接入.md) 第四节 |
| `app/onenet.c` | 同上，含 6 步连接状态机与 JSON 上报 |
| `app/cmd.c` | 同上，含 `strstr + atoi` 的轻量 JSON 取值 |
| `app/ui.c` | [03 · 代码架构](../docs/03-代码架构与任务划分.md) 第二节 |

## 三、重新生成工程

1. 打开 STM32CubeMX，新建工程，选芯片 **STM32F103C8Tx**。
2. 按 [`docs/02-快速上手.md`](../docs/02-快速上手.md) 第二节配置时钟与外设。
3. `Project Manager` → `Toolchain / IDE` 选 **MDK-ARM V5**，工程名 `ESP8266`，`Generate Code`。
4. 把本目录的 `BSP/` 与 `app/` 复制到工程根目录。
5. Keil 里新建两个同名 Group，加入 `.c` 文件；`Options → C/C++ → Include Paths` 添加这两个目录。
6. 打开 `Edit → Configuration → Encoding` 设为 **UTF-8**，否则中文注释乱码。

## 四、编码约定

- 源文件统一 **UTF-8**（无 BOM）。
- 驱动函数命名 `模块_动作()`，返回 `0 = 成功`。
- `app/` 内不出现寄存器操作，所有硬件访问经由 `BSP/`。
- 共享变量一律 `volatile`，并遵守「单写者」约定（见 docs/03 第四节）。

## 五、资源占用参考

| 项目 | 占用 |
| :-- | :-- |
| Flash | 约 38 KB / 64 KB |
| RAM（静态） | 约 6 KB / 20 KB |
| FreeRTOS 堆 | 8 KB |
| 最大任务栈 | `espTask` 2 KB（含 JSON 拼接，不能再小） |
