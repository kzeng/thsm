# THSM

STM32F103C8T6 temperature and humidity sensor firmware MVP.

## Hardware

- MCU: STM32F103C8T6 / BluePill F103C8
- Sensor: DHT11 module
- Communication: DX-LR22-433T22D LoRa UART module

## Current Behavior

- Samples DHT11 every 5 seconds.
- Blinks the board LED once per sampling cycle.
- Prints readings to the debug serial port.
- Sends `THSM` data frames through the LoRa UART module.
- LoRa `AUX` checking is disabled for initial bring-up.
- LoRa downlink debug is enabled and prints received lines as `LORA,RX,<data>`.

Example debug output:

```text
LORA,TX,OK
THSM,1,THSM-0001,1,28.4,45.2,0,0
RAW,2D,02,1C,04,4F,ERR=0,BIT=OK,STEP=0,PULSE=100
```

## Wiring

### DHT11

| DHT11 module | STM32F103C8T6 |
| --- | --- |
| VCC / + | 3.3V |
| GND / - | GND |
| DATA / OUT | PB12 |

### DX-LR22-433T22D

| DX-LR22-433T22D | STM32F103C8T6 | Notes |
| --- | --- | --- |
| VCC | 5V preferred, 3.3V allowed | Module supply range is 3.3-5.5V; 5V helps RF output power. |
| GND | GND | Must share ground with STM32. |
| RX | PA9 / USART1 TX | STM32 sends data to LoRa. |
| TX | PA10 / USART1 RX | STM32 receives data from LoRa. |
| AUX | PB15 | High = busy, low = idle. |
| M0 | Leave unconnected for default AT-control mode | Do not leave floating if `AT+SWITCH=1` is enabled. |
| M1 | Leave unconnected for default AT-control mode | Do not leave floating if `AT+SWITCH=1` is enabled. |

The module UART default is `9600bps/8/N/1`. Its communication level is `3.3V`; do not drive RX with 5V TTL.

For first LoRa bring-up, `LoraAuxEnabled` is `false` in `include/app_config.h`. After TX/RX is confirmed, it can be enabled again if `AUX` is connected to `PB15`.

## Build

```bash
PLATFORMIO_CORE_DIR=/home/zengkai/Codes/thsm/.platformio-core pio run
```

## Upload

```bash
PLATFORMIO_CORE_DIR=/home/zengkai/Codes/thsm/.platformio-core pio run -t upload
```

The default upload protocol is ST-Link.
