# examples

Every example is built and run against one specific SST **port**, so the usual
layout is:

    examples/<port>/<example>/

e.g. `examples/posix/blinky`. The FreeRTOS examples add one platform level
because the same SST FreeRTOS port can run on multiple FreeRTOS kernel ports:

    examples/freertos/<platform>/<example>/

e.g. `examples/freertos/posix/blinky` and
`examples/freertos/cm3/blinky` for Cortex-M3.

## why the port comes first

An example is not just a set of active objects. It also has to

- bring the platform up (threads and the tick source on POSIX, NVIC interrupts
  on Cortex-M, ...),
- implement the `SST_Kernel_init/start/onStart/onIdle` hooks (application/BSP
  side), and
- ship its own `sst_config.h` (configuration travels with the application,
  not with the SST core),

and all three of those are port-specific. Picking the port is therefore the
first thing a reader does.

## adding an example

    examples/<port>/<example>/
    ├── main.c           // the startup order
    ├── <ao>.c/.h        // the active object: task, queue, signals, dispatch,
    │                    //     and the state machine below it
    ├── bsp.c/.h         // the board: peripherals, time base, kernel hooks
    ├── sst_config.h     // the application's own SST configuration
    ├── sm_port.h        // the application's state machine port
    ├── application_signals.h // the common (published) signal space
    ├── Makefile         // links ../../../src and ../../../ports/<port>
    └── README.md

## third-party components

An example may use an external component through `3rd_party/` (git
submodules). After cloning, fetch them with

    git submodule update --init --recursive

- `3rd_party/sm_hsm` is the hierarchical state machine engine used by the
  AO+HSM examples.
- `3rd_party/FreeRTOS-Kernel` pins the official FreeRTOS-Kernel release
  `V11.3.3` for the FreeRTOS port.
- `3rd_party/CMSIS_6` and `3rd_party/cmsis-device-f1` provide the CMSIS
  Cortex-M3 and STM32F103 device files used by `examples/freertos/cm3`.

The SST core itself never references `3rd_party/` -- that is what the `check`
target of `tests/Makefile` asserts.

## ports

| port | state | notes |
|---|---|---|
| `ports/posix` | implemented | one pthread per task, runs on the host |
| `ports/arm-cm` | planned | tasks as NVIC interrupts |
| [`ports/freertos`](../ports/freertos) | implemented | one FreeRTOS task per SST task; [POSIX Blinky](freertos/posix/blinky) |
| `ports/win32` | implemented | one Windows thread per task; [Blinky](win32/blinky) |
