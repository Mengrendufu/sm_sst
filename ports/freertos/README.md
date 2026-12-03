# FreeRTOS port

Build `sst_port.c` with the SST core components you use and the
[FreeRTOS-Kernel](../../3rd_party/FreeRTOS-Kernel) sources for your target.
Put this directory on the SST include path instead of the POSIX or Win32
port. The application provides `sst_config.h` and `FreeRTOSConfig.h`.

## configuration and startup

- Use a single-core FreeRTOS configuration. Enable
  `configSUPPORT_STATIC_ALLOCATION`, `configUSE_TASK_NOTIFICATIONS`,
  `INCLUDE_xTaskGetSchedulerState` and `INCLUDE_vTaskSuspend`.
- For each AO, construct it, call `SST_Task_setStack()` with dedicated
  `StackType_t` storage and its length in **elements**, then call
  `SST_Task_start()` with `SST_PRIO(sstPriority, freertosPriority)`.
  Keep the AO, stack and queue storage alive for the life of the task.
  The low byte is the SST registry index; the high byte is the actual
  FreeRTOS priority, including zero if wanted.
- Start all AOs before running the kernel. This port implements the kernel
  adaptation itself: `SST_Kernel_init()` validates the startup state,
  `SST_Kernel_run()` calls the application `SST_Kernel_onStart()` callback
  and then `vTaskStartScheduler()`, which never returns. Do not compile
  `src/sst_kernel.c` with this port: its bare-metal idle-loop shape does
  not apply because FreeRTOS owns idle and the OS tick. Idle work reaches
  the application through `vApplicationIdleHook()` calling
  `SST_Kernel_onIdle()`, and the application supplies the tick source for
  SST time events. An ISR must not access an AO before its
  `SST_Task_start()` has returned. Do not publish to subscribers before
  the scheduler is running; the scheduler lock is a runtime operation.
- AO notification index 0 belongs to this port. It is a binary wake-up,
  not an event counter. Reserve that index for SST; the SST queue remains
  the source of pending events.

## interrupt and scheduler boundaries

`USE_ISR_API` defaults to enabled. Call `FromISR`
APIs only from interrupts permitted to call FreeRTOS APIs. Initialize one
`SST_Woken` to zero per ISR, pass it through the operations, and call
`SST_PORT_YIELD_FROM_ISR_(&woken)` at the end of an application ISR.
When using a FreeRTOS tick hook, follow the selected FreeRTOS port's
tick-hook scheduling rules instead of treating the hook as a standalone ISR.

The task-context scheduler lock suspends all task scheduling, not just
priorities up to the ceiling. Locks can nest and must be released in reverse
order. This port never returns key 0; passing key 0 to unlock is a contract
violation. Nonzero keys represent the nesting depth, up to 255 levels, and
are checked when unlocked. Do not block or combine these locks with direct
calls to FreeRTOS scheduler suspension. Task-context AO notifications are sent
immediately; while the scheduler is suspended, FreeRTOS pends the resulting
context switch until the outermost unlock. Interrupts remain enabled and ISR
notifications use the normal FreeRTOS `FromISR` path.

## fault reporting

`configASSERT()` is an application macro, so the application also decides
where a kernel assertion goes. Declare the hook in `FreeRTOSConfig.h` and
implement it next to the rest of the board support:

    void vApplicationAssert(char const * module, int label);

    #define configASSERT(expr_) do { \
        if (!(expr_)) { \
            vApplicationAssert(__FILE__, __LINE__); \
        } \
    } while (0)

The declaration belongs in `FreeRTOSConfig.h`, not in `bsp.h`: `FreeRTOS.h`
includes the configuration before `projdefs.h` and `portable.h`, so a
configuration that includes an application or port header pulls in FreeRTOS
types that are not defined yet. The name follows the kernel's own family of
application hooks (`vApplicationIdleHook()`, `vApplicationTickHook()`).

`vApplicationAssert()`, `DBC_fault_handler()` and `SM_onAssert()` should
funnel into one static board-side sink, which reports and resets (or aborts on
a hosted port). Defining `FREERTOS_DBC_DISABLE` removes the hook and leaves
`configASSERT()` with the kernel's default body, which disables interrupts
and stops. An application that installs the FreeRTOS handlers by indirect
routing still sets `configCHECK_HANDLER_INSTALLATION` to 0; that switch only
controls the vector-table check and is independent of this hook.

## host test

Run `make -C tests freertos` on Linux to exercise the port with the pinned
FreeRTOS POSIX simulator. The test covers startup, FIFO/LIFO ordering and
wake-up from task context and the simulated tick interrupt.
