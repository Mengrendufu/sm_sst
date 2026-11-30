//============================================================================
// Super-Simple Tasker (SST/C) POSIX port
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
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
//============================================================================
#include "sst.h"        // Super-Simple Tasker (SST/C)
#include "dbc_assert.h" // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_port") // for DBC assertions in this module

//............................................................................
// the critical section: one global non-recursive mutex
//
// NOTE: the SST core never nests its critical sections (the caller-locked "_"
// primitives exist for that), so a plain mutex is enough -- no nesting
// counter, which could not be kept consistent across threads anyway. A port
// that violates the rule deadlocks on the mutex, which is a contract
// violation.
static pthread_mutex_t l_critMutex_ = PTHREAD_MUTEX_INITIALIZER;

// the start latch: an AO thread must not touch its task before
// SST_Task_start() finished initializing it (the thread is created by
// SST_Task_setPrio(), which runs before the event queue is initialized)
static pthread_mutex_t l_startMutex_ = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t l_startCond_ = PTHREAD_COND_INITIALIZER;
static bool l_started_;

//............................................................................
void SST_portCritEnter_(void) {
    DBC_ALLEGE(100, pthread_mutex_lock(&l_critMutex_) == 0);
}
//............................................................................
void SST_portCritExit_(void) {
    DBC_ALLEGE(110, pthread_mutex_unlock(&l_critMutex_) == 0);
}
//............................................................................
void SST_portCondWait_(pthread_cond_t * const cond) {
    // called from SST_TASK_WAIT_(), i.e. with the critical section held;
    // pthread_cond_wait() releases the mutex while waiting and re-acquires it
    // before returning
    DBC_ALLEGE(120, pthread_cond_wait(cond, &l_critMutex_) == 0);
}

//............................................................................
// the AO thread: get an event (waiting inside), dispatch it, recycle it
static void *SST_portThread_(void * const arg) {
    SST_Task * const me = (SST_Task *)arg;

    // do not touch the task before the port released the AO threads
    (void)pthread_mutex_lock(&l_startMutex_);
    while (!l_started_) {
        (void)pthread_cond_wait(&l_startCond_, &l_startMutex_);
    }
    (void)pthread_mutex_unlock(&l_startMutex_);

    for (;;) {
        SST_Evt const * const e = SST_Task_get_(me); // waits inside
        (*me->dispatch)(me, e);                      // NOTE: virtual call
        SST_GC(e); // the port owns the recycle step after dispatch
    }
    return (void *)0;
}

//............................................................................
void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio) {
    DBC_REQUIRE(200, (0U < prio) && (prio <= SST_MAX_TASK));

    me->prio = prio;

    DBC_ALLEGE(220,
        pthread_cond_init(&me->osCond, (pthread_condattr_t *)0)
        == 0
    );
    DBC_ALLEGE(230,
        pthread_create(&me->thread, (pthread_attr_t *)0,
                       &SST_portThread_, me)
        == 0
    );
    me->threadCreated = true;
}

//............................................................................
void SST_portKernelStart_(void) {
    // the application calls this from its SST_Kernel_start(): the AO threads
    // are parked until here
    (void)pthread_mutex_lock(&l_startMutex_);
    l_started_ = true;
    (void)pthread_cond_broadcast(&l_startCond_); // release all AO threads
    (void)pthread_mutex_unlock(&l_startMutex_);
}

//............................................................................
SST_LockKey SST_Kernel_lock(SST_TaskPrio const ceiling) {
    // no scheduler lock on POSIX: the critical section (the global mutex)
    // already serializes the multicasting publisher
    (void)ceiling;
    return (SST_LockKey)0;
}
//............................................................................
void SST_Kernel_unlock(SST_LockKey const lockKey) {
    (void)lockKey;
}
