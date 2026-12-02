# blinky -- the minimal SST example on FreeRTOS

This example runs the same AO and HSM as [POSIX Blinky](../../../posix/blinky)
on the SST FreeRTOS port and the FreeRTOS-Kernel GCC/POSIX simulator.
It runs on Linux without a board.

`Blinky_start()` supplies static stack and queue storage, and `main()`
starts the FreeRTOS scheduler after the AO is initialized. FreeRTOS runs
at 1000 Hz; the tick hook calls `SST_TimeEvt_tickFromISR()` every ten OS
ticks, keeping the SST tick at 100 Hz. FreeRTOS handles any pending
switch after the hook returns. No software timer daemon is needed.
The periodic time event posts to the AO every 50 SST ticks
(nominally 500 ms); LED output runs in the AO task, not in the interrupt.
The FreeRTOS idle hook calls `SST_Kernel_onIdle()`, which performs one
non-blocking tracer pump step per idle pass in this example. The tracer
runtime uses the same static pool/queue shape as the embedded `sm_blinky`
reference: BSP constructs the channel before the scheduler, supplies bytes
through `SM_Tracer_flushByte_()`, and the idle hook drains the ring with
`SM_Tracer_idle()`. Human-readable LED messages stay on stdout; binary tracer
frames go to stderr.

## build and run

```sh
git submodule update --init --recursive
make -C examples/freertos/posix/blinky run
```

Expected output (stop with Ctrl+C):

```text
blinky: LED off
blinky: LED on
blinky: LED off
...
```

To capture the binary tracer stream separately:

```sh
timeout 2s examples/freertos/posix/blinky/build/blinky \
    >/tmp/blinky.out 2>/tmp/blinky.trace
xxd -g1 /tmp/blinky.trace
```

The example emits one temporary LED-edge record per transition: record `1`,
one payload byte (`0` for off, `1` for on). This is only a pump demonstration,
not the final HSM/SST trace-record contract.
