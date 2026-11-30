# blinky -- the minimal SST example

A single active object toggles a simulated LED every 500 ms. The time base is a
POSIX thread that calls `SST_TimeEvt_tick()` every 100 ms, and the AOs run as
their own POSIX threads (see `ports/posix`).

```
examples/posix/blinky/
├── main.c          // SST_Kernel_init -> start the AOs -> SST_Kernel_run
├── blinky.h/.c     // the active object (event handler + a periodic TimeEvt)
├── bsp.h/.c        // the board: LED, time base, kernel bring-up hooks
├── sst_config.h    // this application's SST configuration
└── Makefile        // links the app + ../../../src + ../../../ports/posix
```

Layering this example demonstrates:

| Layer | File | What it owns |
|---|---|---|
| application | `main.c` | the startup order |
| active object | `blinky.c` | event handling, `SST_TimeEvt` |
| BSP | `bsp.c` | the LED, the time base, and `SST_Kernel_init/start/onStart/onIdle` |
| port | `../../../ports/posix` | critical section, wake-up, one thread per AO |
| core | `../../../src` | scheduler, queues, events, time events |

`sst_config.h` is part of this application, not of the SST core: every
application ships its own configuration file and puts it on the include path
(the port header is the only place that includes it).

```sh
make -C examples/posix/blinky run
```

Adding another active object: declare its `SST_Task`, its queue storage and its
`init`/`dispatch` handlers, then start it with `SST_Task_start()` before
`SST_Kernel_run()`. Event pools (`SST_EVT_POOL_NUM > 0`) are only needed for
dynamically allocated events (`SST_NEW`).
