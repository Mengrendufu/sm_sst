# blinky -- the minimal SST example on Win32

The same active object and HSM as the [POSIX example](../../posix/blinky):
each `BLINKY_TIMEOUT_SIG` toggles a simulated LED. `bsp.c` supplies the
Win32 time base, console LED output and kernel hooks.

## the Win32 port

- One Win32 thread per AO. Start all AOs before `SST_Kernel_run()`;
  their threads wait at a common start latch until `SST_Kernel_start()`.
- An exclusive SRW lock protects the core's critical sections. Each AO has a
  condition variable that is signaled when its queue becomes non-empty.
- SST priorities are registry indexes. This host port leaves thread
  scheduling to Windows and does not provide a scheduler lock or ISR APIs.
- The BSP's idle pass calls `Sleep()` before `SST_TimeEvt_tick()`. The
  nominal blink interval is 500 ms; actual timing depends on Windows.

## build and run

From an MSYS2 MinGW shell with GCC and GNU Make:

```sh
git submodule update --init --recursive
make -C examples/win32/blinky run CC=gcc
```

For a cross-build, use `make -C examples/win32/blinky CC=x86_64-w64-mingw32-gcc`
and run `build/blinky.exe` on Windows.

Expected trace (stop with Ctrl+C):

```text
blinky: LED off
blinky: LED on
blinky: LED off
...
```

To check the native port's startup, FIFO and publish/subscribe behavior:

```sh
make -C tests win32 WIN32_CC=gcc
./tests/build/test_port_win32.exe
```
