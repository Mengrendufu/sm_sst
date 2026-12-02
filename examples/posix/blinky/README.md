# blinky -- the minimal SST example

An event-driven framework skeleton with one active object, whose event handling
is a hierarchical state machine (`3rd_party/sm_hsm`). The AO blinks a simulated
LED, and the AOs run as their own POSIX threads (see `ports/posix`).

The time base needs no thread of its own: the kernel's idle pass is the ticker.
`SST_Kernel_onIdle()` sleeps one period of `BSP_TICKS_PER_SEC` (100 Hz, so 10 ms)
and then calls `SST_TimeEvt_tick()`, exactly where a bare-metal BSP would let the
idle pass sleep while SysTick does the ticking.

## layout

    examples/posix/blinky/
    ├── main.c                 // SST_Kernel_init -> BSP_init -> AO ctor/start
    │                          //     -> SST_Kernel_run
    ├── blinky.h               // the AO object, its signals, AO_Blinky,
    │                          //     ctor/start
    ├── blinky.c               // the whole AO: instance, queue, SST glue and
    │                          //     the state machine below it
    ├── bsp.h/.c               // the board: LED, time base, kernel hooks,
    │                          //     DBC_fault_handler, SM_onAssert
    ├── sst_config.h           // this application's SST configuration
    ├── sm_port.h              // this application's sm_hsm port
    ├── application_signals.h  // the common signal space ([0, PUB_MAX)),
    │                          //     reserved for publish/subscribe
    ├── Makefile               // app + ../../../src + ../../../ports/posix
    │                          //     + ../../../3rd_party/sm_hsm
    └── README.md

One header and one file per AO, the way QP/QM generate them. `blinky.h` is the
whole interface: the signals, the opaque `AO_Blinky` handle and ctor/start. A
user of this AO includes that one header and posts one of its signals to
`AO_Blinky`; it never sees the object layout, and never learns that a state
machine answers -- the header does not even include the HSM port.

`blinky.c` holds everything else, in this order: the object (private to the
file), the instance and the SST glue (init/dispatch, ctor/start), then the state
machine. Keeping the machine in the same translation unit is not laziness -- it
has no data of its own, so every action borrows the object through
`container_of()` from the `SM_Hsm` member. It cannot be a component of its own:
there is nothing to hand it except the object that owns it. Splitting it out
would only add a private header to carry two calls between two halves of the
same object.

## the state machine

    Off ---- BLINKY_TIMEOUT_SIG (every 500 ms) ----> On
     ^                                               |
     +---------------- BLINKY_TIMEOUT_SIG -----------+

- `Off::entry` drives the LED dark; `On::entry` lights it. The state name is
  the LED state, so the machine has no data of its own to keep.
- The periodic `SST_TimeEvt` (`BSP_TICKS_PER_SEC / 2` = 500 ms) is armed once,
  in the top-most initial transition; from then on every `BLINKY_TIMEOUT_SIG`
  hands the LED to the other state.
- Each entry drives the LED through `BSP_ledOn()` / `BSP_ledOff()`, and the
  board prints it, so the trace is the state machine running.

## layering

| Layer | File | What it owns |
|---|---|---|
| application | `main.c` | the startup order |
| facade | `blinky.h` | the signals, `AO_Blinky`, ctor/start |
| active object | `blinky.c` (upper half) | the object, the instance, the queue, the forwarding |
| state machine | `blinky.c` (lower half) | the states and their actions (no data) |
| BSP | `bsp.c` | the LED, the time base, `SST_Kernel_init/start/onStart/onIdle`, `DBC_fault_handler`, `SM_onAssert` |
| port | `../../../ports/posix` | critical section, wake-up, one thread per AO (the kernel thread ticks) |
| core | `../../../src` | scheduler, queues, events, time events |
| state machine engine | `../../../3rd_party/sm_hsm` | HSM dispatch, initial transitions |

`sst_config.h`, `sm_port.h` and `application_signals.h` are part of this
application, not of the SST core or of the HSM engine: the port headers are the
only place that include the first two, so every application ships its own.

A violated contract is fatal: `DBC_fault_handler()` prints `contract violated:
module:label` and kills the program with `abort()`, and the state machine
assertions reach the same place through `SM_onAssert()`.

The signals of an AO start at `APPLICATION_PUB_SIG_MAX`, so the range
`[0, APPLICATION_PUB_SIG_MAX)` stays free for common signals and for the
publish/subscribe table. No value is reserved: a time event, a publication and
a plain post all accept 0 as well as any other signal. Nothing is published yet:
the table is empty and the first common signal will take the value 0.

## build and run

The HSM engine is a git submodule, so fetch it first:

```sh
git submodule update --init --recursive
make -C examples/posix/blinky run
```

Expected trace:

```
blinky: LED off
blinky: LED on
blinky: LED off
blinky: LED on
...
```

## adding another active object

Add `<ao>.h` (the AO object, its signals, `AO_<ao>` and ctor/start) and
`<ao>.c` (the instance, the queue, the glue and, below it, the state machine if
the AO uses one) next to `main.c`. The AO object owns the data and the machine
owns the logic, but they are one file because the machine reaches the object
through `container_of()`. Start it from `main.c` before `SST_Kernel_run()`. Event pools
(`SST_EVT_POOL_NUM > 0`) are only needed for dynamically allocated events
(`SST_NEW`).
