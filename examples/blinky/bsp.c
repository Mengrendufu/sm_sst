// the board support for the blinky example
//
// NOTE: the kernel bring-up hooks (SST_Kernel_init/start/onStart/onIdle) belong
// to the application/BSP; the SST port only ships the platform mechanism.

#include <stdio.h>
#include <time.h>
#include <pthread.h>

#include "sst.h"
#include "dbc_assert.h"
#include "bsp.h"

// the DBC fault handler: the last line of defence of the application (a real
// target would log, save a fault record and reset here)
void DBC_fault_handler(char const * const module, int const label) {
    (void)fprintf(stderr, "SST assertion failed: %s:%d\n", module, label);
    (void)fflush(stderr);
    for (;;) { // stop -- the real system resets or halts here
    }
}

// the board: one simulated LED
static unsigned l_led;

// the time base: a periodic thread that ticks the SST time events
static unsigned l_periodMs;
static pthread_t l_tickThread;

void BSP_ledToggle(void) {
    l_led ^= 1U;
    printf("blinky: LED %s\n", (l_led != 0U) ? "on " : "off");
    (void)fflush(stdout);
}

static void *BSP_tickThread_(void * const arg) {
    (void)arg;

    struct timespec period;
    period.tv_sec = (time_t)(l_periodMs / 1000U);
    period.tv_nsec = (long)(l_periodMs % 1000U) * 1000000L;

    for (;;) {
        (void)nanosleep(&period, (struct timespec *)0);
        SST_TimeEvt_tick(); // account one tick for every armed time event
    }
    return (void *)0;
}

void BSP_tickStart(unsigned const periodMs) {
    if (periodMs > 0U) {
        l_periodMs = periodMs;
        (void)pthread_create(&l_tickThread, (pthread_attr_t *)0,
                             &BSP_tickThread_, (void *)0);
    }
}

// the application/BSP side of the SST kernel hooks -------------------------
void SST_Kernel_init(void) {
}

void SST_Kernel_start(void) {
    SST_portKernelStart_(); // release the AO threads of the POSIX port
    BSP_tickStart(100U);    // 100 ms per tick
}

void SST_Kernel_onStart(void) {
}

void SST_Kernel_onIdle(void) {
    // the AOs and the time base run in their own threads, so the kernel loop
    // only has to park here
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 10000000L; // 10 ms
    (void)nanosleep(&ts, (struct timespec *)0);
}
