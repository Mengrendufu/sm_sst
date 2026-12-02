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
#ifndef SST_PORT_H_
#define SST_PORT_H_

//............................................................................
// no-return annotation for functions that never return
#ifndef SST_NORETURN
    #if defined(__GNUC__)
        #define SST_NORETURN __attribute__((noreturn))
    #elif defined(_MSC_VER)
        #define SST_NORETURN __declspec(noreturn)
    #else
        #define SST_NORETURN _Noreturn
    #endif
#endif // SST_NORETURN

#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>

//............................................................................
// SST configuration for the POSIX port
//
// "sst_config.h" is distributed with the APPLICATION: every application
// ships its own and puts it on the include path (see the blinky example)
#include "sst_config.h"

//............................................................................
#if (!defined(SST_LOG2) && defined(__has_builtin))
    #if __has_builtin(__builtin_clz)
        #define SST_LOG2(x_) ((uint8_t)(32 - __builtin_clz((unsigned)(x_))))
    #endif // __has_builtin(__builtin_clz)
#endif // (!defined(SST_LOG2) && defined(__has_builtin))

// NOTE: POSIX has no interrupt context, so the ISR-side APIs do not exist
#ifndef USE_ISR_API
#define USE_ISR_API 0
#endif

//............................................................................
// one POSIX thread per SST task, 1-based priority in range 1..SST_MAX_TASK
typedef uint8_t SST_TaskPrio;

// the scheduler lock key (POSIX uses the critical section instead)
typedef uint32_t SST_LockKey;

#define SST_SCHED_STAT
#define SST_SCHED_LOCK(ceiling_)  ((void)(ceiling_))
#define SST_SCHED_UNLOCK()        ((void)0)

// additional per-task port attributes (injected into struct SST_Task)
#define SST_PORT_TASK_ATTR  \
    pthread_t thread;       /* the AO thread */         \
    pthread_cond_t osCond;  /* the wake-up object */    \
    bool threadCreated      /* thread created? */;

//............................................................................
// the critical section is one global non-recursive mutex plus a nesting
// counter (see sst_port.c)
#define SST_PORT_CRIT_STAT
#define SST_PORT_CRIT_ENTRY() SST_portCritEnter_()
#define SST_PORT_CRIT_EXIT()  SST_portCritExit_()

void SST_portCritEnter_(void);
void SST_portCritExit_(void);

// wait for the task's condition variable; must be called with the SST
// critical section held exactly once (pthread_cond_wait releases the mutex)
void SST_portCondWait_(pthread_cond_t * const cond);

// release the AO threads; the application calls this from its own
// SST_Kernel_start() implementation
void SST_portKernelStart_(void);

// the task wake-up: called inside the critical section, only when the task
// queue became non-empty
#define SST_TASK_NOTIFY_(me_) \
    (void)pthread_cond_signal(&(me_)->osCond)

// block until the task queue is not empty; NOTE: the condition re-checked
// after every wake-up is what makes a lost signal harmless
#define SST_TASK_WAIT_(me_)                                   \
    do {                                                      \
        while (SST_EQueue_isEmpty(&(me_)->eQueue)) {          \
            SST_portCondWait_(&(me_)->osCond);                \
        }                                                     \
    } while (0)

#endif // SST_PORT_H_
