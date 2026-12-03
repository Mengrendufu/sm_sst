//============================================================================
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "sst.h"
#include "dbc_assert.h"
#include "sm_port.h"
#include "bsp.h"

// Fault reporting ===========================================================
#if !defined(DBC_DISABLE) || \
    !defined(SM_DBC_DISABLE) || !defined(FREERTOS_DBC_DISABLE)

static
SST_NORETURN
void BSP_fault_(char const * const module, int const label) {
    (void)fprintf(stderr, "contract violated: %s:%d\n", module, label);
    (void)fflush(stderr);
    (void)abort();
}

#endif /* !defined(DBC_DISABLE) || \
          !defined(SM_DBC_DISABLE) || !defined(FREERTOS_DBC_DISABLE) */

//============================================================================
#ifndef DBC_DISABLE
DBC_NORETURN
void DBC_fault_handler(char const * const module, int const label) {
    BSP_fault_(module, label);
}
#endif // ndef DBC_DISABLE

#ifndef SM_DBC_DISABLE
SM_NORETURN
void SM_onAssert(char const * const module, int const label) {
    BSP_fault_(module, label);
}
#endif // ndef SM_DBC_DISABLE

#ifndef FREERTOS_DBC_DISABLE
SST_NORETURN
void vApplicationAssert(char const * const module, int const label) {
    BSP_fault_(module, label);
}
#endif // ndef FREERTOS_DBC_DISABLE

//============================================================================
_Static_assert(configTICK_RATE_HZ >= BSP_TICKS_PER_SEC &&
               (configTICK_RATE_HZ % BSP_TICKS_PER_SEC) == 0U,
               "The FreeRTOS tick rate must be a multiple of the SST tick rate");

void BSP_init(void) {
    struct SM_Tracer_Frame {
        void *sto[(SM_TRACER_LEN - 1U) / sizeof(void *) + 1U];
    };
    static struct SM_Tracer_Frame l_tracerPool[16U];
    static void *l_tracerQueue[16U];

    SM_Tracer_ctor(&SM_Tracer_inst,
                   (void *)l_tracerPool, sizeof(l_tracerPool),
                   (unsigned char)sizeof(l_tracerPool[0]),
                   (void *)l_tracerQueue,
                   (unsigned char)(sizeof(l_tracerQueue) / sizeof(l_tracerQueue[0])));
}

void BSP_ledOn(void) {
    (void)printf("blinky: LED on\n");
    (void)fflush(stdout);
}

void BSP_ledOff(void) {
    (void)printf("blinky: LED off\n");
    (void)fflush(stdout);
}

//============================================================================
void SM_Tracer_flushByte_(unsigned char byte_) {
    ssize_t const written_ = write(STDERR_FILENO, &byte_, 1U);
    (void)written_; // best-effort trace output; nothing to do if stderr fails
}

//============================================================================
void SST_Kernel_onStart(void) {
    // this demo enables no interrupts of its own; the
    // FreeRTOS SysTick is started by the kernel itself
}

void SST_Kernel_onIdle(void) {
    SM_Tracer_idle(&SM_Tracer_inst);
}

//============================================================================
void vApplicationIdleHook(void) {
    SST_Kernel_onIdle();
}

void vApplicationTickHook(void) {
    static uint32_t l_ticks = 0U;
    SST_Woken woken = 0U;

    if (++l_ticks == (configTICK_RATE_HZ / BSP_TICKS_PER_SEC)) {
        l_ticks = 0U;
        SST_TimeEvt_tickFromISR(&woken);
    }

    SST_PORT_YIELD_FROM_ISR_(&woken);
}
