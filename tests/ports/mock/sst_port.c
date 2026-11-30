#include "sst.h"        // Super-Simple Tasker (SST/C)
#include "dbc_assert.h" // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_port") // for DBC assertions in this module

unsigned mockWaitWithoutSignal_; // waits that had no pending wake-up

unsigned mockWake_(SST_Task * const me) {
    if (me->sigCount == 0U) { // no wake-up pending?
        return 0U;
    }
    --me->sigCount;
    return 1U;
}

// SST Task facilities -------------------------------------------------------
void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio) {
    DBC_REQUIRE(200, (0U < prio) && (prio <= SST_MAX_TASK));

    me->prio = prio;
    me->sigCount = 0U;
}

// SST kernel port hooks -----------------------------------------------------
SST_LockKey SST_Kernel_lock(SST_TaskPrio const ceiling) {
    (void)ceiling;
    return (SST_LockKey)0;
}

void SST_Kernel_unlock(SST_LockKey const lockKey) {
    (void)lockKey;
}
