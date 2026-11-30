//============================================================================
// Super-Simple Tasker (SST/C) time event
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
#include "sst_time_evt.h"       // time event
#include "sst_port.h"           // SST port (critical section)
#include "sst_time_evt_attrs.h" // SST time event attributes
#include "dbc_assert.h"         // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_time_evt") // for DBC assertions in this module

// the time event is linked into the list of armed time events
#define SST_TE_FLAG_LINKED ((uint8_t)0x01U)

//............................................................................
void SST_TimeEvt_ctor(SST_TimeEvt * const me,
                      SST_Signal const sig,
                      SST_Task * const task)
{
    DBC_REQUIRE(100, sig != 0U);
    DBC_REQUIRE(110, task != (SST_Task *)0);

    SST_Evt_ctor(&me->super, sig); // the superclass' ctor

    me->next     = (SST_TimeEvt *)0;
    me->task     = task;
    me->ctr      = 0U;
    me->interval = 0U;
    me->flags    = 0U; // not linked until armed
}
//............................................................................
void SST_TimeEvt_arm(SST_TimeEvt * const me,
                     SST_TCtr const ctr,
                     SST_TCtr const interval)
{
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(200, ctr != 0U);     // arming needs a non-zero # of ticks
    DBC_REQUIRE(210, me->ctr == 0U); // must not be armed already
    DBC_REQUIRE(220, me->task != (SST_Task *)0);

    me->ctr      = ctr;
    me->interval = interval;

    if ((me->flags & SST_TE_FLAG_LINKED) == 0U) { // not linked yet?
        // NOTE: a newly armed time event is inserted into the "freshly armed"
        // list. Only SST_TimeEvt_tick() moves the freshly armed events into
        // the main list, so that the main list is modified exclusively in one
        // place.
        me->flags |= SST_TE_FLAG_LINKED;
        me->next = SST_timeEvtAttrs_.freshHead;
        SST_timeEvtAttrs_.freshHead = me;
    }

    SST_PORT_CRIT_EXIT();
}
//............................................................................
bool SST_TimeEvt_disarm(SST_TimeEvt * const me) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // was the time event actually armed?
    bool const wasArmed = (me->ctr != 0U);

    // NOTE: for the duration of a single clock tick a time event can be
    // disarmed and yet still linked into the list, because unlinking is
    // performed exclusively in SST_TimeEvt_tick().
    me->ctr      = 0U; // schedule the removal from the list
    me->interval = 0U;

    SST_PORT_CRIT_EXIT();

    return wasArmed;
}
//............................................................................
// the traversal step of a tick pass
//
// NOTE: caller-locked. Scans the armed time events, accounts one tick, and
// returns the first event that must be posted (or NULL when the pass is
// finished). The traversal position is kept in SST_timeEvtAttrs_.cur, so the
// caller can drop the critical section while posting and resume afterwards.
static SST_TimeEvt *SST_TimeEvt_due_(void) {
    SST_TimeEvt **prev = SST_timeEvtAttrs_.cur; // link to update

    for (;;) {
        SST_TimeEvt *te = *prev; // advance down the time event list

        if (te == (SST_TimeEvt *)0) { // end of the main list?
            // set 'te' to the newly-armed linked list
            te = SST_timeEvtAttrs_.freshHead;
            if (te == (SST_TimeEvt *)0) { // no newly-armed time events?
                SST_timeEvtAttrs_.cur = prev;
                return (SST_TimeEvt *)0; // pass finished
            }
            SST_timeEvtAttrs_.freshHead = (SST_TimeEvt *)0;
            *prev = te; // append the freshly armed list to the main list
        }

        SST_TCtr const ctr = te->ctr; // get the member into a temporary

        if (ctr == 0U) { // disarmed -> scheduled for removal?
            *prev = te->next;
            te->flags &= (uint8_t)(~SST_TE_FLAG_LINKED & 0xFFU);
            // do NOT advance the prev pointer
        }
        else if (ctr == 1U) { // is the time event about to expire?
            if (te->interval != 0U) { // periodic time event?
                te->ctr = te->interval; // rearm the time event
                prev = &te->next;
            }
            else { // one-shot time event: automatically disarm
                te->ctr = 0U;
                *prev = te->next;
                te->flags &= (uint8_t)(~SST_TE_FLAG_LINKED & 0xFFU);
                // do NOT advance the prev pointer
            }

            SST_timeEvtAttrs_.cur = prev;
            return te; // this time event must be posted
        }
        else { // the time event keeps timing out
            te->ctr = (SST_TCtr)(ctr - 1U);
            prev = &te->next; // advance to this time event
        }
    }
}
//............................................................................
void SST_TimeEvt_tick(void) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    SST_timeEvtAttrs_.cur = &SST_timeEvtAttrs_.head;

    for (;;) {
        SST_TimeEvt * const te = SST_TimeEvt_due_(); // caller-locked

        if (te == (SST_TimeEvt *)0) { // pass finished?
            break;
        }
        SST_PORT_CRIT_EXIT(); // exit the critical section before posting
        SST_Task_post(te->task, &te->super);
        SST_PORT_CRIT_ENTRY();
    }

    SST_PORT_CRIT_EXIT();
}
#if (USE_ISR_API == 1)
//............................................................................
void SST_TimeEvt_tickFromISR(SST_Woken * const pxWoken) {
    DBC_REQUIRE(300, pxWoken != (SST_Woken *)0);
    *pxWoken = 0U;

    SST_PORT_CRIT_STAT_ISR
    SST_PORT_CRIT_ENTRY_ISR();

    SST_timeEvtAttrs_.cur = &SST_timeEvtAttrs_.head;

    for (;;) {
        SST_TimeEvt * const te = SST_TimeEvt_due_(); // caller-locked

        if (te == (SST_TimeEvt *)0) { // pass finished?
            break;
        }
        SST_PORT_CRIT_EXIT_ISR(); // no nested ISR critical sections
        SST_Task_postFromISR(te->task, &te->super, pxWoken);
        SST_PORT_CRIT_ENTRY_ISR();
    }

    SST_PORT_CRIT_EXIT_ISR();
}
#endif // (USE_ISR_API == 1)
