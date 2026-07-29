# Dev Log

## 2026-07-27 - 温湿度传感器固件 MVP 需求讨论

### 背景

本项目目标是为一个工业室内实验室场景的温湿度传感器节点开发第一版固件 MVP。

第一版重点是跑通完整链路：

- 周期性读取温湿度。
- 通过 LoRa UART 模块上报数据。
- 支持电池供电下的基础低功耗策略。
- 保留后续替换更高精度传感器的接口空间。

### 已确认硬件

- MCU: STM32F103C8T6
- 温湿度传感器: DHT11
- 通信模块: LoRa UART 模块
- 供电: 电池
- 通信方式: LoRa
- 使用场景: 工业、室内、实验室

### 原始问答记录

#### 1. 使用场景

问题：这个温湿度传感器是给什么场景用？

回答：工业，室内，实验室。

#### 2. 硬件是否已确定

问题：目标硬件已经定了吗？

回答：硬件暂时确定为 STM32F103C8T6 + DHT11 + LoRa UART 模块。

#### 3. 供电方式

问题：设备供电方式是什么？

回答：电池。

#### 4. 数据通信方式

问题：数据怎么出去？

回答：LoRa。

#### 5. 采样频率

问题：采样频率要求是什么？

回答：5-30 秒左右。

#### 6. 精度要求

问题：温湿度精度要求是多少？

回答：暂不考虑，后续可以考虑精度更高的传感器，如 DHT22。

#### 7. 剩余设计问题

问题：响应时间、通信策略、功耗策略、协议细节等如何决定？

回答：剩下的由固件方案决定，原则上第一版完成 MVP。

### 当前设计判断

#### DHT11 的限制

DHT11 适合 MVP 原型，但不适合作为长期工业测量的最终方案。

主要限制：

- 精度较低。
- 响应速度一般。
- 单总线时序对 MCU 延时和中断较敏感。
- 在工业实验室环境中，长期可靠性和校准能力有限。

MVP 阶段接受 DHT11，后续应预留 DHT22、SHT3x、SHT4x 或其他 I2C 温湿度传感器的替换空间。

#### STM32F103C8T6 的限制

STM32F103C8T6 可以完成 MVP，但不是极低功耗节点的最佳选择。

MVP 阶段策略：

- 先实现功能闭环。
- 使用基础低功耗模式。
- 避免一开始为了极限功耗引入过多复杂度。

#### LoRa 上报策略

LoRa 发射功耗明显高于 MCU 空闲和传感器采样功耗，因此不建议每 5 秒强制发送一次。

MVP 默认策略：

- 默认采样周期：30 秒。
- 默认上报周期：30 秒。
- 支持配置为 5-30 秒。
- 后续优化方向：采样和上报解耦，例如 30 秒采样、1-5 分钟聚合上报，异常变化立即上报。

### MVP 功能范围

第一版固件必须包含：

- DHT11 温湿度读取。
- DHT11 读取失败重试。
- 温湿度数据有效性检查。
- UART 驱动 LoRa 模块发送数据。
- 固定设备 ID。
- 固定帧格式。
- 周期性采样和上报。
- 基础电池电压采样接口，若硬件 ADC 分压已具备。
- 串口调试日志。
- LED 状态指示。
- 基础错误码。

第一版固件暂不包含：

- OTA 升级。
- LoRaWAN 入网流程。
- 复杂 ACK/重传机制。
- 本地显示屏。
- 按键配置菜单。
- 历史数据持久化缓存。
- 远程配置。
- 传感器校准流程。
- 多传感器自动识别。

### MVP 默认参数

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| 设备 ID | 编译期固定 | 例如 `THSM-0001` |
| 采样周期 | 30 秒 | 后续可改为 Flash 配置 |
| 上报周期 | 30 秒 | MVP 中每次有效采样后上报 |
| DHT11 读取重试 | 3 次 | 每次失败后短延时再试 |
| UART 波特率 | 9600 | 以 LoRa 模块默认值为准，可调整 |
| 数据格式 | ASCII CSV 或简短文本帧 | 优先方便调试 |
| 低功耗策略 | 采样间隔进入 Sleep/Stop | 根据外设唤醒能力确定 |
| 调试日志 | 开发期启用 | 发布版可关闭 |

### 建议数据帧格式

MVP 阶段优先使用易调试文本帧：

```text
THSM,1,THSM-0001,SEQ,TEMP,HUMI,BAT,ERR
```

字段说明：

| 字段 | 含义 |
| --- | --- |
| `THSM` | 固定帧头 |
| `1` | 协议版本 |
| `THSM-0001` | 设备 ID |
| `SEQ` | 递增序号 |
| `TEMP` | 温度，单位摄氏度 |
| `HUMI` | 相对湿度，单位 %RH |
| `BAT` | 电池电压，单位 mV；未知时填 `0` |
| `ERR` | 错误码；正常为 `0` |

示例：

```text
THSM,1,THSM-0001,42,25,56,3700,0
```

DHT11 只能提供整数级温湿度，因此 MVP 中温湿度暂按整数传输。后续切换 DHT22 或 SHT 系列时，可将温度和湿度改为放大 10 或 100 倍的整数，避免浮点传输。

### 建议错误码

| 错误码 | 含义 |
| --- | --- |
| `0` | 正常 |
| `1` | DHT11 无响应 |
| `2` | DHT11 校验失败 |
| `3` | DHT11 数据超时 |
| `4` | LoRa UART 发送失败 |
| `5` | 电池电压过低 |

### 固件模块划分

建议按以下模块开发：

```text
Core
├── app
│   ├── app_main
│   ├── app_config
│   └── app_protocol
├── drivers
│   ├── dht11
│   ├── lora_uart
│   ├── battery_adc
│   └── status_led
└── platform
    ├── delay
    ├── low_power
    └── board
```

各模块职责：

| 模块 | 职责 |
| --- | --- |
| `app_main` | 主循环、调度采样和上报 |
| `app_config` | 默认参数和设备 ID |
| `app_protocol` | 上报帧组包 |
| `dht11` | DHT11 单总线读取和校验 |
| `lora_uart` | UART 发送 LoRa 数据 |
| `battery_adc` | 电池电压读取 |
| `status_led` | 状态灯显示 |
| `delay` | 微秒/毫秒延时 |
| `low_power` | 低功耗进入和唤醒 |
| `board` | 引脚定义和板级初始化 |

### 主循环草案

```text
初始化系统时钟
初始化 GPIO
初始化 UART
初始化 DHT11
初始化 ADC
初始化 LED

循环：
  唤醒
  读取 DHT11
  如果失败，最多重试 3 次
  读取电池电压
  生成数据帧
  通过 LoRa UART 发送
  更新 LED 状态
  进入低功耗等待下一次采样
```

### LED 状态建议

| 状态 | LED 行为 |
| --- | --- |
| 上电启动 | 快闪 3 次 |
| 采样成功并发送 | 短闪 1 次 |
| 传感器错误 | 慢闪 2 次 |
| LoRa 发送错误 | 慢闪 3 次 |
| 低电压 | 每轮长闪 1 次 |

### 功耗策略

MVP 阶段采用保守低功耗策略：

- 采样和发送完成后关闭不必要外设。
- LoRa 模块若支持 Sleep 引脚或 AT 睡眠命令，应在空闲期进入睡眠。
- MCU 在采样间隔进入低功耗模式。
- 使用 RTC 或低功耗定时器唤醒；若 MVP 硬件不具备，则先用普通定时器/延时实现，再优化。

需要特别注意：

- DHT11 读取期间对微秒级时序敏感，读取过程应避免被中断打断。
- LoRa 模块发射期间电流较大，电池和电源稳压必须能承受峰值电流。
- 如果 LoRa 模块没有明确的发送完成信号，MVP 可在 UART 发送后延时等待模块处理完成。

### 后续升级方向

#### 传感器升级

优先考虑：

- DHT22: 与 DHT11 类似，替换成本低，精度更好。
- Sensirion SHT3x/SHT4x: I2C 接口，精度和可靠性更好，更适合产品化。
- Bosch BME280: 可同时提供温度、湿度、气压。

固件上应通过传感器抽象接口降低替换成本：

```c
typedef struct {
    int16_t temperature_x10;
    int16_t humidity_x10;
} thsm_sample_t;

typedef enum {
    SENSOR_OK = 0,
    SENSOR_ERR_NO_RESPONSE,
    SENSOR_ERR_CHECKSUM,
    SENSOR_ERR_TIMEOUT,
} sensor_status_t;
```

#### 通信协议升级

MVP 文本帧适合调试。后续可改为二进制帧：

- 帧头
- 版本
- 设备 ID
- 序号
- 温度
- 湿度
- 电池电压
- 错误码
- CRC

#### 配置能力升级

后续可加入：

- Flash 保存设备 ID。
- Flash 保存采样周期。
- LoRa 下行远程配置。
- 工厂测试命令。
- 低电压阈值配置。

### 第一版验收标准

MVP 固件完成后，应满足：

- 上电后 LED 有启动指示。
- 每 30 秒读取一次 DHT11。
- 读取成功时通过 LoRa UART 输出一帧数据。
- DHT11 失败时能重试，并输出带错误码的数据帧或调试日志。
- LoRa 网关或串口接收端可以看到设备 ID、序号、温度、湿度、电池字段和错误码。
- 连续运行 24 小时不死机。
- 断电重启后能恢复正常上报。

### 当前结论

第一版不追求高精度和复杂协议，重点是完成“传感器采集 -> MCU 处理 -> LoRa 上报 -> 网关接收”的最小闭环。

默认实现方案：

- DHT11 作为当前传感器。
- 30 秒采样并上报。
- UART 文本帧发送。
- 固定设备 ID。
- 基础错误码。
- 基础 LED 状态。
- 预留传感器替换接口。

## 2026-07-27 - PlatformIO 工程初始化

### 环境确认

本机已安装 PlatformIO：

```text
PlatformIO Core, version 6.1.19
```

PlatformIO 可识别 STM32 平台和 BluePill F103C8 开发板：

```text
bluepill_f103c8       STM32F103C8T6  72MHz  64KB   20KB   BluePill F103C8
bluepill_f103c8_128k  STM32F103C8T6  72MHz  128KB  20KB   BluePill F103C8 (128k)
```

同时发现当前 `/home/zengkai/.platformio` 存在权限异常，PlatformIO 命令会在退出阶段报告 `HomeDirPermissionsError`。暂不修改用户主目录权限，先完成项目内工程文件。

### 第一版工程决策

第一版使用 PlatformIO + Arduino framework：

- `platform`: `ststm32`
- `board`: `bluepill_f103c8`
- `framework`: `arduino`
- `upload_protocol`: `stlink`
- `monitor_speed`: `115200`

选择 Arduino framework 的原因：

- 适合快速完成 MVP。
- GPIO、UART、ADC 和延时接口直接可用。
- 不引入外部 DHT 库，避免依赖下载。
- 后续仍可迁移到 STM32Cube/HAL。

### 当前默认引脚

| 功能 | 引脚 | 说明 |
| --- | --- | --- |
| DHT11 DATA | `PB12` | 可在 `include/app_config.h` 中修改 |
| LoRa UART TX | `PA9` / `Serial1 TX` | BluePill 默认 USART1 |
| LoRa UART RX | `PA10` / `Serial1 RX` | BluePill 默认 USART1 |
| LED | `PC13` | BluePill 板载 LED，低电平点亮 |
| 电池 ADC | `PA0` | 当前默认关闭 |

### 已创建文件

```text
platformio.ini
include/app_config.h
include/error_code.h
include/sensor_sample.h
include/dht11.h
include/lora_uart.h
include/status_led.h
include/battery_adc.h
src/main.cpp
src/dht11.cpp
src/lora_uart.cpp
src/status_led.cpp
src/battery_adc.cpp
```

### 当前固件行为

- 上电初始化调试串口、LoRa UART、DHT11、LED 和电池 ADC 接口。
- LED 启动快闪 3 次。
- 默认每 30 秒读取一次 DHT11。
- DHT11 失败时最多重试 3 次。
- 每轮生成一条文本帧并通过 LoRa UART 发送。
- 同一帧也输出到调试串口。
- 正常发送短闪 1 次。
- 传感器错误慢闪 2 次。
- LoRa 发送错误慢闪 3 次。

### 当前数据帧

```text
THSM,1,THSM-0001,SEQ,TEMP,HUMI,BAT,ERR
```

示例：

```text
THSM,1,THSM-0001,42,25.0,56.0,0,0
```

### 当前限制

- 电池 ADC 默认关闭，`BAT` 字段为 `0`，需要确认硬件分压后再启用。
- 低功耗目前只使用周期 `delay`，后续应切换到 Stop/Standby 或合适的低功耗库。
- LoRa 发送目前仅确认 UART 写入完成，不确认空口发送成功。
- DHT11 读取过程中会短时间关闭中断，以保证时序稳定。

### 构建验证

首次直接运行 `pio run` 失败，原因是 PlatformIO 尝试写入 `/home/zengkai/.platformio/platforms.lock`，当前该目录在运行环境中表现为只读或权限异常。

临时解决方式：

```text
PLATFORMIO_CORE_DIR=/home/zengkai/Codes/thsm/.platformio-core pio run
```

由于网络下载受限，项目内 `.platformio-core` 复用了本机已有的 PlatformIO 平台和包：

- `ststm32`
- `framework-arduinoststm32`
- `framework-cmsis`
- `framework-cmsis-stm32f1`
- `toolchain-gccarmnoneeabi`
- `tool-ldscripts-ststm32`
- `tool-stm32duino`
- `tool-openocd`
- `tool-scons`

构建结果：

```text
SUCCESS
RAM:   21.5% (used 4404 bytes from 20480 bytes)
Flash: 43.2% (used 28332 bytes from 65536 bytes)
```

生成固件：

```text
.pio/build/bluepill_f103c8/firmware.bin
```

## 2026-07-27 - DHT11 单项测试模式

当前尚未连接 LoRa 模块，因此先切换到温湿度采集测试：

- 采样周期从 30 秒改为 5 秒。
- `LoraEnabled` 默认设为 `false`。
- 固件不再依赖 LoRa UART 发送。
- 每 5 秒读取一次 DHT11。
- 每轮采集后通过调试串口输出一帧 `THSM` 文本数据。
- 每轮采集后 LED 闪烁 1 次，用于确认主循环正在运行。

当前测试帧仍保持：

```text
THSM,1,THSM-0001,SEQ,TEMP,HUMI,BAT,ERR
```

其中 `ERR = 0` 表示 DHT11 读取成功，其他错误码用于定位传感器连接或时序问题。

### 下载验证

已通过 ST-Link V2 下载 DHT11 单项测试固件。

首次普通上传失败：

```text
Error: open failed
OpenOCD init failed
```

原因是当前运行环境需要额外权限访问 ST-Link USB 设备。提权后上传成功：

```text
Programming Finished
Verified OK
Resetting Target
SUCCESS
```

当前板上固件行为：

- 每 5 秒读取一次 DHT11。
- 每轮 LED 闪烁 1 次。
- 串口输出当前采样帧。
- LoRa 默认关闭，不发送数据到 LoRa 模块。

### 首次串口测试现象

串口输出：

```text
THSM,1,THSM-0001,12,0.0,0.0,0,1
THSM,1,THSM-0001,13,0.0,0.0,0,1
THSM,1,THSM-0001,14,0.0,0.0,0,1
```

`ERR = 1` 对应 `DhtNoResponse`，表示 MCU 发出 DHT11 起始信号后，没有检测到 DHT11 的响应低电平。

优先排查：

- DHT11 DATA 是否接到当前固件配置的 `PB12`。
- DHT11 VCC 是否接 `3.3V`。
- DHT11 GND 是否和 STM32 GND 共地。
- DATA 是否有 `4.7k-10k` 上拉到 `3.3V`，裸 DHT11 必须外接；模块通常已带。
- DHT11 引脚顺序是否看反。
- 如果实际接线不是 `PB12`，需要修改 `include/app_config.h` 中的 `DhtPin`。

### 温湿度数值异常排查

后续观察到串口已有输出，但温湿度数值似乎不正确。

固件增加 DHT 原始字节调试输出：

```text
RAW,B0,B1,B2,B3,B4,ERR=N
```

同时解析逻辑从仅 DHT11 改为自动兼容：

- 若小数字节为 `0`，按 DHT11 解析。
- 若小数字节不为 `0`，按 DHT22/AM2302 解析。

原因：DHT11 和 DHT22 都使用相似单总线时序，但 5 字节数据含义不同。如果模块实际是 DHT22/AM2302，按 DHT11 解析会得到错误温湿度。

### 第二次串口测试现象

串口输出：

```text
THSM,1,THSM-0001,5,0.0,0.0,0,1
RAW,00,00,00,00,00,ERR=1
THSM,1,THSM-0001,6,0.0,0.0,0,1
RAW,00,00,00,00,00,ERR=1
THSM,1,THSM-0001,7,0.0,0.0,0,1
RAW,00,00,00,00,00,ERR=1
```

结论：

- 当前不是 DHT11/DHT22 数据解析错误。
- 当前也不是校验失败。
- `RAW` 全为 `00` 且 `ERR=1`，说明 MCU 没有检测到 DHT 的响应低电平。
- 优先判断为 DATA 接线、上拉、电源、共地、引脚定义或传感器方向问题。

下一步硬件排查应确认：

- DATA 实际是否接到 `PB12`。
- DATA 空闲时是否为高电平。
- 裸 DHT11 的 DATA 是否通过 `4.7k-10k` 上拉到 `3.3V`。
- DHT11 模块的 `+ / OUT / -` 是否接反。
- 若模块 VCC 接 `5V` 且模块自带上拉到 `5V`，不建议直接接 STM32 GPIO，应改为 `3.3V` 供电或做电平转换。

### 第三次串口测试现象

用户确认 DATA 已连接到 `PB12` 后，串口输出：

```text
THSM,1,THSM-0001,45,0.0,0.0,0,3
RAW,25,00,00,00,00,ERR=3
THSM,1,THSM-0001,46,0.0,0.0,0,3
RAW,24,00,00,00,00,ERR=3
THSM,1,THSM-0001,47,0.0,0.0,0,3
RAW,24,00,00,00,00,ERR=3
```

结论：

- DHT 已经开始响应，不再是完全无响应。
- `ERR = 3` 表示读取 40bit 数据过程中发生超时。
- `RAW` 第 1 字节已出现 `0x24/0x25`，说明前几个 bit 能被读到，后续 bit 中断。

固件调整：

- DHT 响应阶段超时从 `100us` 放宽到 `200us`。
- DHT bit 阶段超时从 `70-100us` 放宽到 `200us`。
- bit 判 `1` 阈值从 `40us` 调整为 `50us`。
- 启动后增加 `2000ms` DHT 上电稳定等待。

若调整后仍超时，应优先确认 DATA 空闲电平、外部上拉电阻、线长和供电稳定性。

### 第四次串口测试现象

时序放宽到 `200us` 后，仍出现：

```text
THSM,1,THSM-0001,2,0.0,0.0,0,3
RAW,2B,00,00,00,00,ERR=3
THSM,1,THSM-0001,3,0.0,0.0,0,3
RAW,2B,00,00,00,00,ERR=3
```

结论：

- `0x2B` 十进制为 `43`，像是合理的 DHT11 湿度整数值。
- 当前很可能已经正确读完第 1 字节，但在后续 bit 阶段超时。
- 继续将响应和 bit 超时窗口放宽到 `500us`。
- 原始调试行新增失败 bit 和阶段：

```text
RAW,B0,B1,B2,B3,B4,ERR=N,BIT=X,STEP=Y
```

`STEP` 含义：

| STEP | 含义 |
| --- | --- |
| `1` | 等待 DHT 响应低电平失败 |
| `2` | 等待 DHT 响应高电平失败 |
| `3` | 等待第一个数据 bit 的低电平失败 |
| `4` | 等待某个 bit 的高电平失败 |
| `5` | 等待某个 bit 高电平结束失败 |
| `6` | 校验失败 |

### 第五次固件调整

第四次测试固定失败在：

```text
RAW,2B,00,00,00,00,ERR=3,BIT=8,STEP=4
```

该现象表示第 1 字节 `0x2B` 读完后，等待第 8 bit 的高电平失败。`0x2B` 对应湿度 `43%`，说明前 8 bit 大概率读取正确。

可疑点：旧读取循环在每个 bit 之间会立即做移位和判定。DHT11 的 `0` bit 高电平只有约 `26-28us`，如果 bit 间处理时间偏长，可能错过第二字节中连续 `0` bit 的短高脉冲。

固件调整：

- 先连续捕获 40 个 bit 的高电平宽度。
- 捕获完成后再统一组装 5 字节数据。
- `RAW` 调试行新增 `PULSE` 字段，表示最近一次成功捕获的高脉冲宽度。

### 第六次固件调整

连续捕获版本仍固定失败在：

```text
RAW,00,00,00,00,00,ERR=3,BIT=8,STEP=4,PULSE=0
```

该输出中的 `RAW` 全 0 是诊断实现导致的：中途失败时尚未执行组字节逻辑，因此已捕获的前 8 bit 没有被打印出来。

固件调整：

- 即使中途超时，也会先把已捕获 bit 组装进 `RAW` 字节。
- DHT 测试模式下将读取重试次数从 `3` 临时改为 `1`。
- 重试延时从 `1200ms` 改为 `2000ms`，后续恢复重试时更贴近 DHT11 采样限制。

目的：确保串口日志反映每 5 秒第一次读取的真实结果，而不是被后续重试覆盖。

### 关于现成 DHT11 库

PlatformIO 可使用现成 DHT 库，例如：

- Adafruit `DHT sensor library`
- Rob Tillaart `DHTlib`

当前本机 PlatformIO 缓存中没有 DHT 库，直接通过 `lib_deps` 下载会受当前网络限制影响。因此先不引入外部依赖，改用更接近常见 Arduino DHT 库的 `pulseIn()` 读取方式：

- MCU 输出低电平启动 DHT。
- 切回输入上拉释放 DATA。
- 使用 `pulseIn()` 捕获 DHT 响应低/高脉冲。
- 使用 `pulseIn()` 依次捕获 40 个 bit 的低/高脉冲。

这样可以绕开手写 `digitalRead() + micros()` 循环在 STM32 Arduino core 下可能存在的时序开销问题。

## 2026-07-29 - DX-LR22-433T22D LoRa 模组接入

### 文档来源

阅读资料：

- `docs/01 模块技术手册/DX-LR22-433T22D模组技术手册.pdf`
- `docs/02 模块功能应用指导/DX-LR22-433T22D模组_串口UART_应用指导.pdf`

### 文档关键信息

- 模块通信接口：UART。
- 串口默认参数：`9600bps/8/N/1`。
- 上电默认处于传输模式，可以直接透明传输数据。
- 默认传输模式：透明传输。
- 默认功耗模式：高时效模式。
- 默认射频参数：`433.15MHz`、`LEVEL2`、`22dBm`。
- 供电范围：`3.3V-5.5V`，典型值 `5V`。
- 通信电平：典型 `3.3V`，手册明确提示使用 `5V TTL` 有烧毁风险。
- 单次发送最大长度：`230Byte`。
- `AUX`：高电平表示发送/接收/模式切换中，低电平表示完成。

### STM32F103C8T6 连接方式

| DX-LR22-433T22D | STM32F103C8T6 | 说明 |
| --- | --- | --- |
| `VCC` | `5V` 优先，`3.3V` 可用 | 模块供电范围 `3.3-5.5V`，5V 更利于发射功率 |
| `GND` | `GND` | 必须共地 |
| `RX` | `PA9 / USART1_TX` | STM32 发给 LoRa |
| `TX` | `PA10 / USART1_RX` | LoRa 发给 STM32 |
| `AUX` | `PB15` | 忙闲检测，高忙低闲 |
| `M0` | 第一版不接 | 默认 `AT+SWITCH=0`，通过 AT 指令控制模式 |
| `M1` | 第一版不接 | 默认 `AT+SWITCH=0`，通过 AT 指令控制模式 |

注意：

- LoRa 模块 `RX/TX/AUX` 是 `3.3V` 通信电平，不能接 `5V TTL`。
- 若后续执行 `AT+SWITCH=1` 开启硬件模式控制，`M0/M1` 不应悬空；可接 MCU GPIO 或固定下拉到高时效模式。
- 发射时电流有峰值，建议 LoRa 模块 VCC 旁靠近放置 `100uF + 0.1uF` 去耦电容。

### 固件更新

- `LoraEnabled` 从 `false` 改为 `true`。
- LoRa UART 使用 `Serial1`，即 `PA9/PA10`。
- LoRa UART 波特率保持文档默认值 `9600`。
- 新增 `LoraAuxPin = PB15`。
- 新增 `LoraAuxEnabled = true`。
- LoRa 发送前等待 `AUX` 低电平空闲。
- UART `flush()` 后再次等待 `AUX` 低电平，确认模块发送/处理完成或超时。

### 接收端无数据排查

接收端第二个 DX-LR22-433T22D 通过 `/dev/ttyUSB1` 可连接，但收不到数据。

第一怀疑点：发送端固件启用了 `AUX` 忙闲检测。如果 `AUX -> PB15` 未连接、接错或电平状态不符合预期，`lora.sendLine()` 会等待超时并返回失败，导致没有真正写入 LoRa UART。

固件临时调整：

- `LoraAuxEnabled` 改为 `false`，初次联调时不使用 AUX 门控。
- 发送后调试串口输出：

```text
LORA,TX,OK
```

或：

```text
LORA,TX,FAIL
```

待透明传输确认正常后，再连接 `AUX -> PB15` 并重新开启 `LoraAuxEnabled`。

### LoRa 双向联调固件

接收端 `/dev/ttyUSB1` 可连接，但仍收不到发送端数据。发送端调试串口显示：

```text
LORA,TX,OK
THSM,1,THSM-0001,13,27.8,37.0,0,0
RAW,25,00,1B,08,48,ERR=0,BIT=OK,STEP=0,PULSE=25
```

结论：

- STM32 已经把数据写入发送端 LoRa UART。
- 仍不能证明两个 LoRa 模块空口参数一致。
- 仍不能证明接收端模块处于透明传输/高时效模式，而不是 AT/休眠/空中唤醒模式。

固件新增联调功能：

- 每轮先发送短帧：

```text
PING,SEQ
```

- 再发送完整 `THSM` 数据帧。
- 等待期间轮询 LoRa UART RX，如果收到下行数据，调试串口输出：

```text
LORA,RX,<data>
```

用途：

- `/dev/ttyUSB1` 若能收到 `PING`，说明发送端到接收端空口链路正常。
- `/dev/ttyUSB1` 若发送文本后，STM32 调试串口出现 `LORA,RX,...`，说明接收端到发送端空口链路正常。

### LoRa 透明传输验证完成

接收端 `/dev/ttyUSB1` 已收到：

```text
PING,3
THSM,1,THSM-0001,2,27.8,37.1,0,0
```

结论：

- STM32 到发送端 LoRa UART 正常。
- 发送端 LoRa 到接收端 LoRa 空口链路正常。
- 接收端 LoRa 到 USB-TTL 串口正常。
- DHT11 采集正常。

后续按正式 MVP 方向调整：

- 关闭临时 `PING`。
- 保留正式 `THSM` 数据帧上报。
- 保留 LoRa RX 调试，方便后续测试下行配置。
- `AUX` 暂时继续关闭，后续低功耗或发送忙闲检测需要时再恢复。

### 第七次串口测试现象

`pulseIn()` 版本输出：

```text
RAW,84,10,00,00,00,ERR=3,BIT=12,STEP=4,PULSE=69
RAW,84,00,00,00,00,ERR=3,BIT=12,STEP=4,PULSE=25
RAW,94,00,00,00,00,ERR=3,BIT=12,STEP=4,PULSE=25
```

结论：

- `pulseIn()` 版本比原始版本更不稳定，前 8 bit 不再保持合理的 `0x2B`。
- 继续使用外部库思路，但不依赖下载：改为成熟 DHT 库常见的“脉冲计数法”。

固件调整：

- 读取阶段重新关闭中断。
- 对每个 bit 分别记录低电平和高电平持续计数。
- 用 `highCount > lowCount` 判断 bit `1`，否则判断为 bit `0`。
- 避免依赖固定微秒阈值，降低 STM32 Arduino core 和 `digitalRead()` 固定开销的影响。

### 第八次串口测试现象

脉冲计数法读取成功：

```text
THSM,1,THSM-0001,2,717.2,1152.2,0,0
RAW,2D,02,1C,04,4F,ERR=0,BIT=OK,STEP=0,PULSE=100
```

校验正确：

```text
0x2D + 0x02 + 0x1C + 0x04 = 0x4F
```

但解析结果明显错误。原因是自动解析规则把该数据误判为 DHT22：

- 按 DHT22 解析：湿度 `1152.2%`，温度 `717.2°C`，明显不合理。
- 按 DHT11 小数格式解析：湿度 `45.2%`，温度 `28.4°C`，合理。

固件调整：

- DHT22 解析前增加合理性检查。
- 若 DHT22 原始湿度大于 `100.0%` 或温度大于 `80.0°C`，回退为 DHT11 小数格式。
