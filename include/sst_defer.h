//============================================================================
// Super-Simple Tasker (SST/C) event deferral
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
#ifndef SST_DEFER_H_
#define SST_DEFER_H_

#include <stdbool.h>

#include "sst_evt.h"
#include "sst_equeue.h"
#include "sst_task.h"

// the deferred-event facility of a task
//
// NOTE: the queue operations themselves live in EventQueue; these three are
// grouped on SST_Task because they are the task side of deferral. The QP/C
// counterpart keeps them on QActive for the same reason -- the task priority
// is what feeds the QS tracing of the defer/recall/flush events.
bool SST_Task_defer(SST_Task const * const me,
                    SST_EQueue * const eq,
                    SST_Evt const * const e);

bool SST_Task_recall(SST_Task * const me, SST_EQueue * const eq);

uint16_t SST_Task_flushDeferred(SST_Task const * const me,
                                SST_EQueue * const eq,
                                uint16_t const num);

#endif // SST_DEFER_H_
