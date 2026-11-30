//============================================================================
// Super-Simple Tasker (SST/C) event queue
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
#include "sst_equeue.h" // event queue
#include "sst_port.h"   // SST port (critical section)
#include "dbc_assert.h"  // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_equeue") // for DBC assertions in this module

//............................................................................
void SST_EQueue_init(SST_EQueue * const me,
                     SST_Evt const ** const qSto,
                     uint16_t const qLen)
{
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // qLen must fit in the SST_QCtr dynamic range (+1 for the front event)
#if (SST_EQUEUE_CTR_SIZE == 1U)
    DBC_REQUIRE(400, qLen < 0xFFU);
#elif (SST_EQUEUE_CTR_SIZE == 2U)
    DBC_REQUIRE(400, qLen < 0xFFFFU);
#endif

    // a usable queue needs storage and a positive length
    // NOTE: SST has no user of a zero-length queue (in QP/C it exists only
    // for QTicker, which reuses the head/tail members)
    DBC_REQUIRE(410, (qSto != (SST_Evt const **)0) && (qLen > 0U));

    me->frontEvt = (SST_Evt const *)0; // no events in the queue
    me->ring = qSto;                   // the beginning of the ring buffer
    me->end  = (SST_QCtr)qLen;         // index of the last element
    me->head = 0U;                     // head index: for inserting events
    me->tail = 0U;                     // tail index: for removing events
    me->nFree = (SST_QCtr)(qLen + 1U); // +1 for frontEvt
    me->nMin  = me->nFree;             // minimum so far

    SST_PORT_CRIT_EXIT();
}
//............................................................................
bool SST_EQueue_enFIFO(SST_EQueue * const me,
                       SST_Evt const * const e)
{
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    bool const status = SST_EQueue_insert_(me, e);

    SST_PORT_CRIT_EXIT();
    return status;
}
//............................................................................
bool SST_EQueue_insert_(SST_EQueue * const me,
                         SST_Evt const * const e)
{
    DBC_REQUIRE(100, e != (SST_Evt const *)0);

    SST_QCtr nFree = me->nFree; // get member into temporary

    bool const status = (nFree != 0U); // is there a free slot?
    if (status) { // the event can be posted
#if (SST_EVT_POOL_NUM > 0U)
        if (e->poolId != 0U) { // is it a mutable event?
            SST_Evt_refCtr_inc_(e); // increment the reference counter
        }
#endif // (SST_EVT_POOL_NUM > 0U)

        --nFree;           // one free entry just used up
        me->nFree = nFree; // update the original
        if (me->nMin > nFree) { // is this the new minimum?
            me->nMin = nFree;   // update the minimum so far
        }

        if (me->frontEvt == (SST_Evt const *)0) { // is the queue empty?
            me->frontEvt = e; // deliver the event directly
        }
        else { // queue was not empty, insert into the ring buffer
            SST_QCtr head = me->head;

            me->ring[head] = e; // insert e into the buffer
            if (head == 0U) {   // need to wrap the head?
                head = me->end;
            }
            --head;            // advance the head (counter-clockwise)
            me->head = head;   // update the original
        }
    }
    return status;
}
//............................................................................
bool SST_EQueue_enLIFO(SST_EQueue * const me, SST_Evt const * const e) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    bool const status = SST_EQueue_insertLIFO_(me, e);

    SST_PORT_CRIT_EXIT();
    return status;
}
//............................................................................
bool SST_EQueue_insertLIFO_(SST_EQueue * const me,
                             SST_Evt const * const e)
{
    DBC_REQUIRE(200, e != (SST_Evt const *)0);

    SST_QCtr nFree = me->nFree; // get member into temporary

    bool const status = (nFree != 0U); // is there a free slot?
    if (status) { // the event can be posted
#if (SST_EVT_POOL_NUM > 0U)
        if (e->poolId != 0U) { // is it a mutable event?
            SST_Evt_refCtr_inc_(e); // increment the reference counter
        }
#endif // (SST_EVT_POOL_NUM > 0U)

        --nFree;           // one free entry just used up
        me->nFree = nFree; // update the original
        if (me->nMin > nFree) { // is this the new minimum?
            me->nMin = nFree;   // update the minimum so far
        }

        SST_Evt const * const frontEvt = me->frontEvt;
        me->frontEvt = e; // deliver the event directly to the front

        if (frontEvt != (SST_Evt const *)0) { // was the queue NOT empty?
            SST_QCtr tail = me->tail;

            ++tail;
            if (tail == me->end) { // need to wrap the tail?
                tail = 0U;         // wrap around
            }
            me->tail = tail;       // update the original
            me->ring[tail] = frontEvt;
        }
    }
    return status;
}
//............................................................................
SST_Evt const *SST_EQueue_get(SST_EQueue * const me) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    SST_Evt const * const e = SST_EQueue_remove_(me);

    SST_PORT_CRIT_EXIT();
    return e;
}
//............................................................................
SST_Evt const *SST_EQueue_remove_(SST_EQueue * const me) {
    // always remove the event from the front
    SST_Evt const * const e = me->frontEvt;

    if (e != (SST_Evt const *)0) { // is the queue NOT empty?
        SST_QCtr nFree = me->nFree; // get member into temporary

        ++nFree;           // one more free entry in the queue
        me->nFree = nFree; // update the # free

        if (nFree <= me->end) { // any events in the ring buffer?
            // remove the event from the tail
            SST_QCtr tail = me->tail;

            SST_Evt const * const frontEvt = me->ring[tail];

            // the queue must have at least one event (at the front)
            DBC_ASSERT(350, frontEvt != (SST_Evt const *)0);

            me->frontEvt = frontEvt; // update the original

            if (tail == 0U) { // need to wrap the tail?
                tail = me->end; // wrap around
            }
            --tail;             // advance the tail (counter-clockwise)
            me->tail = tail;    // update the original
        }
        else {
            me->frontEvt = (SST_Evt const *)0; // the queue becomes empty

            // all entries in the queue must be free (+1 for frontEvt)
            DBC_INVARIANT(370, nFree == (SST_QCtr)(me->end + 1U));
        }
    }
    return e;
}
//............................................................................
uint16_t SST_EQueue_getUse(SST_EQueue const * const me) {
    // NOTE: no critical section, safe to call inside one
    uint16_t nUse = 0U;
    if (me->frontEvt != (SST_Evt const *)0) { // queue not empty?
        nUse = (uint16_t)((uint16_t)me->end + 1U - (uint16_t)me->nFree);
    }
    return nUse;
}
//............................................................................
uint16_t SST_EQueue_getFree(SST_EQueue const * const me) {
    // NOTE: no critical section, safe to call inside one
    return (uint16_t)me->nFree;
}
//............................................................................
uint16_t SST_EQueue_getMin(SST_EQueue const * const me) {
    // NOTE: no critical section, safe to call inside one
    return (uint16_t)me->nMin;
}
//............................................................................
bool SST_EQueue_isEmpty(SST_EQueue const * const me) {
    // NOTE: no critical section, safe to call inside one
    return me->frontEvt == (SST_Evt const *)0;
}
