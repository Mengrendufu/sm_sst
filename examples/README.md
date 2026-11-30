# examples

Every example is built and run against one specific SST **port**, so the layout
is:

    examples/<port>/<example>/

e.g. `examples/posix/blinky`.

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
    ├── main.c         // the startup order
    ├── <ao>.c/.h      // the active object(s)
    ├── bsp.c/.h       // the board: peripherals, time base, kernel hooks
    ├── sst_config.h   // the application's own SST configuration
    ├── Makefile       // links ../../../src and ../../../ports/<port>
    └── README.md

## ports

| port | state | notes |
|---|---|---|
| `ports/posix` | implemented | one pthread per task, runs on the host |
| `ports/arm-cm` | planned | tasks as NVIC interrupts |
| `ports/freertos` | planned | one FreeRTOS task per SST task |
| `ports/win32` | planned | Windows threads |
