//============================================================================
// Super-Simple Tasker (SST/C) event deferral
//
// Copyright (C) 2006-2023 Quantum Leaps, <state-machine.com>.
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
#include "sst_defer.h" // event deferral
#include "sst_port.h"   // SST port (critical section)
#include "dbc_assert.h" // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_defer") // for DBC assertions in this module

//............................................................................
bool SST_Task_defer(SST_Task const * const me,
                    SST_EQueue * const eq,
                    SST_Evt const * const e)
{
    DBC_REQUIRE(100, me != (SST_Task const *)0);
    DBC_REQUIRE(110, eq != (SST_EQueue *)0);

    // returns false if the deferred queue is full
    return SST_EQueue_enFIFO(eq, e);
}

//............................................................................
bool SST_Task_recall(SST_Task * const me, SST_EQueue * const eq) {
    DBC_REQUIRE(200, me != (SST_Task *)0);
    DBC_REQUIRE(210, eq != (SST_EQueue *)0);

    // get the event from the deferred queue
    SST_Evt const * const e = SST_EQueue_get(eq);
    if (e == (SST_Evt const *)0) { // no event available?
        return false;
    }

    // post the event to the front of the task queue;
    // NOTE: asserts internally if the posting overflows the queue
    SST_Task_postLIFO(me, e);

#if (SST_EVT_POOL_NUM > 0U)
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    if (e->poolId != 0U) { // mutable event?
        // after posting to the task queue, the event must be referenced at
        // least twice: once in the deferred queue (the SST_EQueue_get() did
        // NOT decrement the reference counter) and once in the task queue
        DBC_ASSERT(230, e->refCtr >= 2U);

        // decrement once to account for removing the event from the
        // deferred queue
        SST_Evt_refCtr_dec_(e);
    }

    SST_PORT_CRIT_EXIT();
#endif // (SST_EVT_POOL_NUM > 0U)

    return true;
}
//............................................................................
uint16_t SST_Task_flushDeferred(SST_Task const * const me,
                                SST_EQueue * const eq,
                                uint16_t const num)
{
    DBC_REQUIRE(300, me != (SST_Task const *)0);
    DBC_REQUIRE(310, eq != (SST_EQueue *)0);

    uint16_t n = 0U; // the flushed event counter
    while (n < num) { // below the requested number?
        SST_Evt const * const e = SST_EQueue_get(eq);
        if (e == (SST_Evt const *)0) { // queue ran out of events
            break;
        }
        ++n; // count one more flushed event
        SST_Evt_gc(e); // recycle the event
    }

    return n;
}
