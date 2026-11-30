//============================================================================
// Super-Simple Tasker (SST/C) API (all components)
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
#ifndef SST_H_
#define SST_H_

// Configuration (per application, in its own "sst_config.h" on the include
// path -- see the example):
//   SST_MAX_TASK, SST_EVT_POOL_NUM, SST_MPOOL_CTR_SIZE,
//   SST_EQUEUE_CTR_SIZE, SST_TIMEEVT_CTR_SIZE
#include "sst_helpers.h"
#include "sst_clz.h"
#include "sst_mpool.h"
#include "sst_evt.h"
#include "sst_equeue.h"
#include "sst_task.h"
#include "sst_kernel.h"
#include "sst_time_evt.h"
#include "sst_defer.h"
#include "sst_pubsub.h"

#endif // SST_H_
