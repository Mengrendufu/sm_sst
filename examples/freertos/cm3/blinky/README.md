# blinky -- SST example on FreeRTOS/ARM Cortex-M3

This example targets the STM32F103ZET6 board used by the embedded
`sm_blinky` reference project. It uses CMSIS core/device files directly;
no STM32 HAL is used.

- LED: PB5, active low
- tracer UART: USART1 TX on PA9, 115200 8N1
- clock: 8 MHz HSE through PLL x9, SYSCLK 72 MHz
- flash layout: standalone image at `0x08000000`

The application shape matches the POSIX FreeRTOS example: one AO+HSM,
SST time events from the FreeRTOS tick hook, and a tracer pump in the
idle hook.

## build

```sh
git submodule update --init --recursive
make -C examples/freertos/cm3/blinky
```

Artifacts:

```text
examples/freertos/cm3/blinky/build/blinky.elf
examples/freertos/cm3/blinky/build/blinky.hex
examples/freertos/cm3/blinky/build/blinky.map
```

The example emits two temporary records per LED edge: record `1` from the
HSM (`0` for off, `1` for on) and record `2` from the BSP after the GPIO
write (`1` for on, `0` for off). This is only a pump demonstration, not the
final HSM/SST trace-record contract.

## flash and trace

Use a J-Link Commander script for `STM32F103ZE` over SWD and load
`build/blinky.hex` as a standalone image at `0x08000000`. On the WSL/Windows
setup used for this example, keep the serial terminal closed while programming;
open COM12 only after the flash operation has completed.

After reset, the UART emits framed tracer bytes at 115200 8N1. A correctly
pumping demo interleaves record `1` (HSM intent) with record `2` (BSP LED
write), payloads alternating:

```text
seq=n   recId=1 payload=01   HSM: transition to on
seq=n+1 recId=2 payload=01   BSP: LED on written
seq=n+2 recId=1 payload=00   HSM: transition to off
seq=n+3 recId=2 payload=00   BSP: LED off written
```
