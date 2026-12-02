//============================================================================
// Super-Simple Tasker (SST/C) task (active object)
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
#ifndef SST_TASK_H_
#define SST_TASK_H_

#include <stdint.h>
#include "sst_port.h" // SST_TaskPrio, SST_MAX_TASK, TASK_ATTR/OPER
#include "sst_evt.h"
#include "sst_equeue.h"

// the configured # of task priorities must fit the registry bitmask
#if ((SST_MAX_TASK == 0U) || (SST_MAX_TASK > 32U))
    #error "SST_MAX_TASK must be in range 1..32"
#endif

typedef struct SST_Task SST_Task;
typedef void (*SST_Handler)(SST_Task * const me, SST_Evt const * const e);

struct SST_Task {
    SST_Handler init;
    SST_Handler dispatch;

    SST_EQueue eQueue;
    SST_TaskPrio prio;

#ifdef SST_PORT_TASK_ATTR
    SST_PORT_TASK_ATTR
#endif // SST_PORT_TASK_ATTR
};

#ifdef SST_PORT_TASK_OPER
SST_PORT_TASK_OPER
#endif // SST_PORT_TASK_OPER

void SST_Task_ctor(SST_Task * const me,
                   SST_Handler const init,
                   SST_Handler const dispatch);

// ie is optional: it is the initialization parameter for the init handler,
// so pass (SST_Evt const *)0 when the AO needs none
void SST_Task_start(SST_Task * const me,
                    SST_TaskPrio const prio,
                    SST_Evt const ** const qSto, uint16_t const qLen,
                    SST_Evt const * const ie);

void SST_Task_post(SST_Task * const me, SST_Evt const * const e);
void SST_Task_postLIFO(SST_Task * const me, SST_Evt const * const e);

#if (USE_ISR_API == 1)
// Cumulative context-switch request shared by the SST ISR-side APIs.
// The caller initializes it to zero at ISR entry,
// passes it to each operation,
// then requests a context switch through the port at ISR exit if non-zero.
//
// SST_TASK_NOTIFY_FROM_ISR_ may set a request but must never clear one.
// Convert any native RTOS result into this flag; do not pass its address to
// an RTOS API that expects a different pointer type.
typedef uint8_t SST_Woken;

void SST_Task_postFromISR(SST_Task * const me, SST_Evt const * const e,
                          SST_Woken * const pxWoken);
#endif // (USE_ISR_API == 1)

// IPort: assign the priority and prepare task resources.
// Called before registration, queue initialization and the init handler.
// The port must not let the task dispatch until startup is complete.
void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio);

void SST_Task_register_(SST_Task * const me);
void SST_Task_unregister_(SST_Task * const me);

SST_Evt const *SST_Task_get_(SST_Task * const me);

uint16_t SST_Task_getQueueUse(uint8_t const prio);
uint16_t SST_Task_getQueueFree(uint8_t const prio);
uint16_t SST_Task_getQueueMin(uint8_t const prio);

#endif // SST_TASK_H_
