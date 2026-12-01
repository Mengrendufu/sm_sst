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
#ifndef SST_PORT_H_
#define SST_PORT_H_

#include <stdbool.h>
#include <stdint.h>

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600 // SRW locks and condition variables
#endif
#include <windows.h>

//............................................................................
// SST configuration for the Win32 port
#include "sst_config.h"

// the Win32 port uses threads only, not the ISR-side APIs
#ifndef USE_ISR_API
#define USE_ISR_API 0
#endif

#ifndef USE_ISR_POOL_API
#define USE_ISR_POOL_API 0
#endif

//............................................................................
// one Win32 thread per SST task; priority is the SST registry index
typedef uint8_t SST_TaskPrio;
typedef uint32_t SST_LockKey;

// additional per-task port attributes (injected into struct SST_Task)
#define SST_PORT_TASK_ATTR  \
    CONDITION_VARIABLE osCond; /* the wake-up object */

// additional port operations (injected into sst_task.h)
#define SST_PORT_TASK_OPER  \
    void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio);

//............................................................................
// the critical section is one global non-recursive SRW lock
#define SST_PORT_CRIT_STAT
#define SST_PORT_CRIT_ENTRY() SST_portCritEnter_()
#define SST_PORT_CRIT_EXIT()  SST_portCritExit_()

void SST_portCritEnter_(void);
void SST_portCritExit_(void);

// wait with the critical section held exactly once
void SST_portCondWait_(CONDITION_VARIABLE * const cond);

// release the AO threads, called from the application's SST_Kernel_start()
void SST_portKernelStart_(void);

// called inside the critical section when the queue became non-empty
#define SST_TASK_NOTIFY_(me_) \
    WakeConditionVariable(&(me_)->osCond)

#define SST_TASK_WAIT_(me_)                                   \
    do {                                                      \
        while (SST_EQueue_isEmpty(&(me_)->eQueue)) {            \
            SST_portCondWait_(&(me_)->osCond);                 \
        }                                                     \
    } while (0)

#endif // SST_PORT_H_
