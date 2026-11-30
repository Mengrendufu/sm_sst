//============================================================================
// Super-Simple Tasker (SST/C) event orchestrator attributes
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
#ifndef SST_EVT_ATTRS_H_
#define SST_EVT_ATTRS_H_

#include "sst_evt.h"

#if (SST_EVT_POOL_NUM > 0U)
#include "sst_mpool.h"
#endif // (SST_EVT_POOL_NUM > 0U)

typedef struct SST_EvtAttrs {
#if (SST_EVT_POOL_NUM > 0U)
    SST_MPool pools[SST_EVT_POOL_NUM];
    uint8_t maxPool;
#else // (SST_EVT_POOL_NUM == 0U)
    uint8_t dummy;
#endif // (SST_EVT_POOL_NUM > 0U)
} SST_EvtAttrs;

extern SST_EvtAttrs SST_evtAttrs_;

#endif // SST_EVT_ATTRS_H_
