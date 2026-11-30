//============================================================================
// Super-Simple Tasker (SST/C) time event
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
#ifndef SST_TIME_EVT_H_
#define SST_TIME_EVT_H_

#include <stdint.h>

#include "sst_port.h" // SST_TIMEEVT_CTR_SIZE
#include "sst_evt.h"
#include "sst_task.h"

#if (SST_TIMEEVT_CTR_SIZE == 2U)
typedef uint16_t SST_TCtr;
#elif (SST_TIMEEVT_CTR_SIZE == 4U)
typedef uint32_t SST_TCtr;
#else
#error "SST_TIMEEVT_CTR_SIZE must be 2U or 4U"
#endif

typedef struct SST_TimeEvt SST_TimeEvt;
struct SST_TimeEvt {
    SST_Evt super;
    SST_TimeEvt *next;
    SST_Task *task;
    SST_TCtr ctr;
    SST_TCtr interval;
    uint8_t flags;
};

void SST_TimeEvt_ctor(SST_TimeEvt * const me,
                      SST_Signal const sig,
                      SST_Task * const task);
void SST_TimeEvt_arm(SST_TimeEvt * const me,
                     SST_TCtr const ctr,
                     SST_TCtr const interval);
bool SST_TimeEvt_disarm(SST_TimeEvt * const me);
void SST_TimeEvt_tick(void);

#if (USE_ISR_API == 1)
void SST_TimeEvt_tickFromISR(SST_Woken * const pxWoken);
#endif // (USE_ISR_API == 1)

#endif // SST_TIME_EVT_H_
