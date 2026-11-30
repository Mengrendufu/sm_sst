//============================================================================
// Super-Simple Tasker (SST/C) port to the host (reference port for tests)
//
// Copyright (C) 2006-2023 Quantum Leaps, <state-machine.com>.
//
// SPDX-License-Identifier: MIT
//============================================================================
#include "sst.h"        // Super-Simple Tasker (SST/C)
#include "dbc_assert.h" // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_port") // for DBC assertions in this module

SST_TaskPrio SST_portPrio_; // last priority seen by the port

// SST Task facilities -----------------------------------------------------
void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio) {
    //! @pre only the low byte is the SST logical priority
    DBC_REQUIRE(200, (0U < (uint8_t)prio) &&
                     ((uint8_t)prio <= SST_MAX_TASK));

    me->prio = prio;
    SST_portPrio_ = prio;
}

// SST kernel port hooks ----------------------------------------------------
SST_LockKey SST_Kernel_lock(SST_TaskPrio const ceiling) {
    (void)ceiling;
    return (SST_LockKey)0;
}

void SST_Kernel_unlock(SST_LockKey const lockKey) {
    (void)lockKey;
}
