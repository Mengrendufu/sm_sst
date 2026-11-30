//============================================================================
// Super-Simple Tasker (SST/C) time event attributes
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
#ifndef SST_TIME_EVT_ATTRS_H_
#define SST_TIME_EVT_ATTRS_H_

struct SST_TimeEvt;

typedef struct SST_TimeEvtAttrs {
    struct SST_TimeEvt *head;      // the list of armed time events
    struct SST_TimeEvt *freshHead; // the list of newly armed time events
    struct SST_TimeEvt **cur;      // traversal position of a tick pass
} SST_TimeEvtAttrs;

extern SST_TimeEvtAttrs SST_timeEvtAttrs_;

#endif // SST_TIME_EVT_ATTRS_H_
