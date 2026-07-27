# THSM

STM32F103C8T6 temperature and humidity sensor firmware MVP.

## Hardware

- MCU: STM32F103C8T6 / BluePill F103C8
- Sensor: DHT11 module
- Planned communication: LoRa UART module
- Current test mode: DHT11 sampling only

## Current Behavior

- Samples DHT11 every 5 seconds.
- Blinks the board LED once per sampling cycle.
- Prints readings to the debug serial port.
- LoRa transmission is currently disabled in `include/app_config.h`.

Example output:

```text
THSM,1,THSM-0001,1,28.4,45.2,0,0
RAW,2D,02,1C,04,4F,ERR=0,BIT=OK,STEP=0,PULSE=100
```

## Wiring

| DHT11 module | STM32F103C8T6 |
| --- | --- |
| VCC / + | 3.3V |
| GND / - | GND |
| DATA / OUT | PB12 |

## Build

```bash
PLATFORMIO_CORE_DIR=/home/zengkai/Codes/thsm/.platformio-core pio run
```

## Upload

```bash
PLATFORMIO_CORE_DIR=/home/zengkai/Codes/thsm/.platformio-core pio run -t upload
```

The default upload protocol is ST-Link.

