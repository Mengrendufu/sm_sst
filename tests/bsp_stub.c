// the application/BSP side of the SST kernel hooks
//
// NOTE: SST_Kernel_init()/start()/onStart()/onIdle() belong to the
// application (BSP), not to the SST port -- the port ships the platform
// mechanism, the application decides what to bring up and what to do when
// there is nothing to do.

#include "sst.h"
#include "bsp_stub.h"

void (*SST_bspOnIdleFn_)(void); // optional idle hook for the tests

void SST_Kernel_init(void) {
}

void SST_Kernel_start(void) {
}

void SST_Kernel_onStart(void) {
}

void SST_Kernel_onIdle(void) {
    if (SST_bspOnIdleFn_ != (void (*)(void))0) {
        (*SST_bspOnIdleFn_)();
    }
}
