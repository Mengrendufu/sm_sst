//============================================================================
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "sst.h"
#include "dbc_assert.h"
#include "sm_assert.h"
#include "bsp.h"

//============================================================================
DBC_NORETURN
void DBC_fault_handler(char const * const module, int const label) {
    (void)fprintf(stderr, "contract violated: %s:%d\n", module, label);
    (void)fflush(stderr);
    (void)abort();
}

SM_NORETURN void SM_onAssert(char const * const module,
                             int const label) {
    DBC_fault_handler(module, label);
}

//============================================================================
void BSP_init(void) {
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
void SST_Kernel_init(void) {
}

void SST_Kernel_start(void) {
    SST_portKernelStart_(); // release the AO threads of the POSIX port
}

void SST_Kernel_onStart(void) {
}

void SST_Kernel_onIdle(void) {
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = (long)(1000000000L / (long)BSP_TICKS_PER_SEC);
    (void)nanosleep(&ts, (struct timespec *)0);
    SST_TimeEvt_tick();
}
