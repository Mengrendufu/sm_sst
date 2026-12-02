//============================================================================
// Super-Simple Tasker (SST/C) kernel (initialization and idle loop)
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
#ifndef SST_KERNEL_H_
#define SST_KERNEL_H_

#include "sst_port.h" // SST_LockKey, SST_TaskPrio
#include "sst_task.h"

// the port ships the platform mechanism, the application (BSP) decides what
// to bring up:
//   SST_Kernel_init()    -> port:  platform init, called once by the
//                                  application before SST_Task_start()
//   SST_Kernel_start()   -> port:  start the kernel / scheduler
//   SST_Kernel_onStart() -> BSP:   enable the board interrupts
//   SST_Kernel_onIdle()  -> BSP:   one idle pass (sleep, watchdog, ...)
//   SST_Kernel_run()     -> core:  start, onStart, then the idle loop
//                                  (never returns)
void SST_Kernel_init(void);
void SST_Kernel_start(void);
int  SST_Kernel_run(void);

void SST_Kernel_onStart(void);
void SST_Kernel_onIdle(void);

// Scheduler-lock contract:
// - use SST_SCHED_STAT, SST_SCHED_LOCK() and SST_SCHED_UNLOCK() in the same
//   scope; ports either implement the lock or compile these macros to no-ops
// - the lock is a task-context operation
// - nested locks must be unlocked in reverse order of acquisition
// - the lock holder must not block or directly manipulate scheduler
//   suspension
// - ports with real locking use the hidden key to validate nesting; key 0 is
//   reserved for implementations without scheduler locking
SST_LockKey SST_Kernel_lock(SST_TaskPrio const ceiling);
void SST_Kernel_unlock(SST_LockKey const lockKey);

#endif // SST_KERNEL_H_
