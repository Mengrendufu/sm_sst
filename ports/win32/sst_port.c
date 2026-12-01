//============================================================================
// Super-Simple Tasker (SST/C) Win32 port
//
// Copyright (C) 2005-2023 Quantum Leaps, <state-machine.com>.
//
// SPDX-License-Identifier: MIT
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
//============================================================================
#include "sst.h"        // Super-Simple Tasker (SST/C)
#include "dbc_assert.h" // Design By Contract (DBC) assertions

#include <process.h>   // _beginthreadex()

DBC_MODULE_NAME("sst_port") // for DBC assertions in this module

//............................................................................
static SRWLOCK l_critLock_ = SRWLOCK_INIT;

// AO threads are created before their queues and init handlers are ready.
static SRWLOCK l_startLock_ = SRWLOCK_INIT;
static CONDITION_VARIABLE l_startCond_ = CONDITION_VARIABLE_INIT;
static bool l_started_;

//............................................................................
void SST_portCritEnter_(void) {
    AcquireSRWLockExclusive(&l_critLock_);
}
//............................................................................
void SST_portCritExit_(void) {
    ReleaseSRWLockExclusive(&l_critLock_);
}
//............................................................................
void SST_portCondWait_(CONDITION_VARIABLE * const cond) {
    DBC_ALLEGE(120,
        SleepConditionVariableSRW(cond, &l_critLock_, INFINITE, 0U) != 0
    );
}

//............................................................................
// the AO thread: get an event (waiting inside), dispatch it, recycle it
static unsigned __stdcall SST_portThread_(void * const arg) {
    SST_Task * const me = (SST_Task *)arg;

    AcquireSRWLockExclusive(&l_startLock_);
    while (!l_started_) {
        DBC_ALLEGE(130,
            SleepConditionVariableSRW(&l_startCond_, &l_startLock_,
                                      INFINITE, 0U) != 0
        );
    }
    ReleaseSRWLockExclusive(&l_startLock_);

    for (;;) {
        SST_Evt const * const e = SST_Task_get_(me); // waits inside
        (*me->dispatch)(me, e);                      // NOTE: virtual call
        SST_GC(e); // the port owns the recycle step after dispatch
    }
    return 0U;
}

//............................................................................
void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio) {
    DBC_REQUIRE(200, (0U < prio) && (prio <= SST_MAX_TASK));

    me->prio = prio;
    InitializeConditionVariable(&me->osCond);

    HANDLE const thread = (HANDLE)_beginthreadex(
        NULL, 0U, &SST_portThread_, me, 0U, NULL
    );
    DBC_ASSERT(230, thread != NULL);

    // The AO thread lives until process exit; the port does not join it.
    DBC_ALLEGE(240, CloseHandle(thread) != 0);
}

//............................................................................
void SST_portKernelStart_(void) {
    AcquireSRWLockExclusive(&l_startLock_);
    l_started_ = true;
    WakeAllConditionVariable(&l_startCond_);
    ReleaseSRWLockExclusive(&l_startLock_);
}

//............................................................................
SST_LockKey SST_Kernel_lock(SST_TaskPrio const ceiling) {
    // Win32 scheduling is left to the host OS.
    (void)ceiling;
    return (SST_LockKey)0;
}
//............................................................................
void SST_Kernel_unlock(SST_LockKey const lockKey) {
    (void)lockKey;
}
