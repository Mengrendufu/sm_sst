//============================================================================
// Super-Simple Tasker (SST/C) event queue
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
#ifndef SST_EQUEUE_H_
#define SST_EQUEUE_H_

#include <stdbool.h>
#include <stdint.h>

#include "sst_port.h" // SST_EQUEUE_CTR_SIZE
#include "sst_evt.h"

#if (SST_EQUEUE_CTR_SIZE == 1U)
typedef uint8_t SST_QCtr;
#elif (SST_EQUEUE_CTR_SIZE == 2U)
typedef uint16_t SST_QCtr;
#else
#error "SST_EQUEUE_CTR_SIZE must be 1U or 2U"
#endif

typedef struct SST_EQueue {
    SST_Evt const *frontEvt;
    SST_Evt const **ring;
    SST_QCtr end;
    SST_QCtr head;
    SST_QCtr tail;
    SST_QCtr nFree;
    SST_QCtr nMin;
} SST_EQueue;

void SST_EQueue_init(SST_EQueue * const me,
                     SST_Evt const ** const qSto,
                     uint16_t const qLen);
bool SST_EQueue_enFIFO(SST_EQueue * const me,
                       SST_Evt const * const e);
bool SST_EQueue_enLIFO(SST_EQueue * const me, SST_Evt const * const e);
SST_Evt const *SST_EQueue_get(SST_EQueue * const me);

// NOTE: the "_" functions below do NOT apply the critical section -- the
// caller must already hold it. This is what lets SST_Task notify the task
// inside the very same critical section as the insertion.
bool SST_EQueue_insert_(SST_EQueue * const me, SST_Evt const * const e);
bool SST_EQueue_insertLIFO_(SST_EQueue * const me, SST_Evt const * const e);
SST_Evt const *SST_EQueue_remove_(SST_EQueue * const me);

uint16_t SST_EQueue_getUse(SST_EQueue const * const me);
uint16_t SST_EQueue_getFree(SST_EQueue const * const me);
uint16_t SST_EQueue_getMin(SST_EQueue const * const me);
bool SST_EQueue_isEmpty(SST_EQueue const * const me);

#endif // SST_EQUEUE_H_
