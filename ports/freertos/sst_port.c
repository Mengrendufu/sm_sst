//============================================================================
// Super-Simple Tasker (SST/C) FreeRTOS port
//
// SPDX-License-Identifier: MIT
//============================================================================
#include "sst_task.h"   // task (active object)
#include "sst_task_attrs.h"
#include "sst_kernel.h" // scheduler lock
#include "dbc_assert.h" // Design By Contract (DBC) assertions

//============================================================================
DBC_MODULE_NAME("sst_port") // for DBC assertions in this module

//============================================================================
static uint8_t l_lockDepth_;

//............................................................................
static void SST_portThread_(void * const arg) {
    SST_Task * const me = (SST_Task *)arg;

    for (;;) {
        SST_Evt const * const e = SST_Task_get_(me); // waits inside
        (*me->dispatch)(me, e);                      // NOTE: virtual call
        SST_GC(e);
    }
}

//............................................................................
void SST_Task_setStack(SST_Task * const me, StackType_t * const stack,
                       configSTACK_DEPTH_TYPE const stackDepth)
{
    DBC_REQUIRE(100, (stack != NULL) &&
                     (stackDepth >= configMINIMAL_STACK_SIZE));

    me->stack = stack;
    me->stackDepth = stackDepth;
}

//............................................................................
void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio) {
    UBaseType_t const freertosPrio = (UBaseType_t)(prio >> 8U);
    DBC_REQUIRE(200, xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED);
    DBC_REQUIRE(210, freertosPrio < configMAX_PRIORITIES);
    DBC_REQUIRE(220, (me->stack != NULL) &&
                     (me->stackDepth >= configMINIMAL_STACK_SIZE));

    me->prio = prio;
    me->thread = xTaskCreateStatic(&SST_portThread_, "SST",
                                  me->stackDepth, me, freertosPrio,
                                  me->stack, &me->osTask);
    DBC_ASSERT(230, me->thread != NULL);
}

//............................................................................
SST_LockKey SST_Kernel_lock(SST_TaskPrio const ceiling) {
    // FreeRTOS suspends scheduling globally, not up to a ceiling.
    (void)ceiling;
    if (l_lockDepth_ == 0U) {
        DBC_REQUIRE(300, xTaskGetSchedulerState() == taskSCHEDULER_RUNNING);
        vTaskSuspendAll();
    }
    DBC_REQUIRE(305, l_lockDepth_ < UINT8_MAX);
    ++l_lockDepth_;
    return (SST_LockKey)l_lockDepth_;
}
//............................................................................
void SST_Kernel_unlock(SST_LockKey const lockKey) {
    (void)lockKey;
    DBC_REQUIRE(310, l_lockDepth_ != 0U &&
                     lockKey == (SST_LockKey)l_lockDepth_);
    --l_lockDepth_;
    if (l_lockDepth_ == 0U) {
        (void)xTaskResumeAll();
    }
}

//============================================================================
// Kernel adaptation of this hosted port. FreeRTOS owns the idle processing
// and the OS tick, so this port implements the kernel startup itself and
// src/sst_kernel.c (the bare-metal idle-loop shape) must not be compiled
// with it. The scheduler never returns once started, so the application
// callback SST_Kernel_onStart() runs before the start, and idle work reaches
// the application through vApplicationIdleHook() -> SST_Kernel_onIdle().
//............................................................................
void SST_Kernel_init(void) {
    DBC_REQUIRE(400, xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED);
}
//............................................................................
void SST_Kernel_start(void) {
    vTaskStartScheduler(); // never returns when the static memory suffices
}
//............................................................................
int SST_Kernel_run(void) {
    SST_Kernel_onStart(); // application callback before interrupts can fire
    SST_Kernel_start();   // never returns

    return 0; // unreachable; keeps the compiler happy
}
