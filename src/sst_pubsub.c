//============================================================================
// Super-Simple Tasker (SST/C) publish-subscribe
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
#include "sst_pubsub.h"       // publish-subscribe
#include "sst_port.h"         // SST port (critical section)
#include "sst_pubsub_attrs.h" // SST publish-subscribe attributes
#include "sst_task_attrs.h"   // SST task registry attributes
#include "sst_kernel.h"       // kernel (scheduler lock)
#include "sst_clz.h"          // SST_LOG2()
#include "dbc_assert.h"       // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_pubsub") // for DBC assertions in this module

//............................................................................
void SST_PubSub_init(SST_SubscrSet * const subscrSto,
                     SST_Signal const maxPubSig)
{
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // the provided subscrSto must be valid
    DBC_REQUIRE(100, subscrSto != (SST_SubscrSet *)0);

    // the maximum of subscribed signals must be non-zero
    DBC_REQUIRE(110, maxPubSig > 0U);

    SST_pubSubAttrs_.subscrList = subscrSto;
    SST_pubSubAttrs_.maxPubSig  = maxPubSig;

    // initialize all signals in the subscriber list...
    for (SST_Signal sig = 0U; sig < maxPubSig; ++sig) {
        subscrSto[sig] = (SST_SubscrSet)0; // no subscribers to this signal
    }

    SST_PORT_CRIT_EXIT();
}
//............................................................................
void SST_PubSub_subscribe(SST_Task const * const me, SST_Signal const sig) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    uint8_t const p = (uint8_t)me->prio;

    // the SST task priority (the low byte) must be in range
    DBC_REQUIRE(400, (0U < p) && (p <= SST_MAX_TASK));

    // the subscriber task must be registered (started)
    DBC_REQUIRE(410, SST_taskAttrs_.tasks[p] == me);

    // the subscribed signal must be below the maximum of published signals
    DBC_REQUIRE(420, (0U < sig) && (sig < SST_pubSubAttrs_.maxPubSig));

    // insert the task's priority into the subscriber set for the signal
    SST_pubSubAttrs_.subscrList[sig] |= (SST_SubscrSet)1U << (p - 1U);

    SST_PORT_CRIT_EXIT();
}
//............................................................................
void SST_PubSub_unsubscribe(SST_Task const * const me, SST_Signal const sig) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    uint8_t const p = (uint8_t)me->prio;

    // the SST task priority (the low byte) must be in range
    DBC_REQUIRE(500, (0U < p) && (p <= SST_MAX_TASK));

    // the subscriber task must be registered (started)
    DBC_REQUIRE(510, SST_taskAttrs_.tasks[p] == me);

    // the unsubscribed signal must be below the maximum of published signals
    DBC_REQUIRE(520, (0U < sig) && (sig < SST_pubSubAttrs_.maxPubSig));

    // remove the task's priority from the subscriber set for the signal
    SST_pubSubAttrs_.subscrList[sig] &= ~((SST_SubscrSet)1U << (p - 1U));

    SST_PORT_CRIT_EXIT();
}
//............................................................................
//............................................................................
// the next subscriber of the multicast, highest priority first
//
// NOTE: caller-locked (the subscriber registry is read here)
static SST_Task *SST_PubSub_next_(SST_SubscrSet * const psubscr,
                                  uint8_t * const pp)
{
    if (*psubscr == (SST_SubscrSet)0) { // no more subscribers?
        return (SST_Task *)0;
    }

    // p != 0 is guaranteed as the result of SST_LOG2()
    uint8_t const p = (uint8_t)SST_LOG2(*psubscr);
    DBC_ASSERT(620, (p <= SST_MAX_TASK) &&
                    (SST_taskAttrs_.tasks[p] != (SST_Task *)0));

    SST_Task * const target = SST_taskAttrs_.tasks[p];
    *psubscr &= ~((SST_SubscrSet)1U << (p - 1U)); // handled
    *pp = p;
    return target;
}
//............................................................................
void SST_PubSub_publish(SST_Evt const * const e) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // the published event must be valid
    DBC_REQUIRE(600, e != (SST_Evt const *)0);

    // the published event signal must be a user signal below the maximum
    // NOTE: signal 0 is reserved (see SST_Evt_ctor() and SST_TimeEvt_ctor())
    DBC_REQUIRE(610, (0U < e->sig) &&
                     (e->sig < SST_pubSubAttrs_.maxPubSig));

    // make a local, modifiable copy of the subscriber set
    SST_SubscrSet subscr = SST_pubSubAttrs_.subscrList[e->sig];

#if (SST_EVT_POOL_NUM > 0U)
    if (e->poolId != 0U) { // is it a mutable event?
        // NOTE: the reference counter of a mutable event is incremented to
        // prevent premature recycling of the event while multicasting is
        // still in progress. The garbage collection step (SST_GC()) at the
        // end of this function decrements the reference counter and recycles
        // the event if the counter drops to zero. This covers the case when
        // the event was published without any subscribers.
        SST_Evt_refCtr_inc_(e);
    }
#endif // (SST_EVT_POOL_NUM > 0U)

    SST_PORT_CRIT_EXIT();

    if (subscr != (SST_SubscrSet)0) { // any subscribers?
        // (Stack Resource Policy)
        // lock the SST scheduler up to the highest subscriber's priority
        SST_LockKey const lockKey =
            SST_Kernel_lock((SST_TaskPrio)SST_LOG2(subscr));

        uint8_t p;
        for (;;) {
            SST_PORT_CRIT_STAT
            SST_PORT_CRIT_ENTRY();

            SST_Task * const target = SST_PubSub_next_(&subscr, &p);

            SST_PORT_CRIT_EXIT();

            if (target == (SST_Task *)0) { // no more subscribers?
                break;
            }

            // NOTE: SST_Task_post() asserts internally if the task queue
            // overflows
            SST_Task_post(target, e);
        }

        SST_Kernel_unlock(lockKey);
    }

    // the garbage collection step decrements the reference counter and
    // recycles the event if the counter drops to zero
    SST_GC(e);
}
#if (USE_ISR_API == 1)
#if (SST_EVT_POOL_NUM > 0U) && (USE_ISR_POOL_API != 1)
#error "USE_ISR_API with event pools needs USE_ISR_POOL_API"
#endif
//............................................................................
void SST_PubSub_publishFromISR(SST_Evt const * const e,
                               SST_Woken * const pxWoken)
{
    DBC_REQUIRE(900, (e != (SST_Evt const *)0) &&
                     (pxWoken != (SST_Woken *)0));
    *pxWoken = 0U;

    SST_PORT_CRIT_STAT_ISR
    SST_PORT_CRIT_ENTRY_ISR();

    // the published event signal must be a user signal below the maximum
    DBC_REQUIRE(910, (0U < e->sig) &&
                     (e->sig < SST_pubSubAttrs_.maxPubSig));

    // make a local, modifiable copy of the subscriber set
    SST_SubscrSet subscr = SST_pubSubAttrs_.subscrList[e->sig];

#if (SST_EVT_POOL_NUM > 0U)
    if (e->poolId != 0U) { // is it a mutable event?
        SST_Evt_refCtr_inc_(e); // protect it while multicasting
    }
#endif

    SST_PORT_CRIT_EXIT_ISR();

    // NOTE: no scheduler lock in an ISR -- the ISR itself is the highest
    // priority context that can touch the queues
    uint8_t p;
    for (;;) {
        SST_PORT_CRIT_STAT_ISR
        SST_PORT_CRIT_ENTRY_ISR();

        SST_Task * const target = SST_PubSub_next_(&subscr, &p);

        SST_PORT_CRIT_EXIT_ISR();

        if (target == (SST_Task *)0) { // no more subscribers?
            break;
        }
        SST_Task_postFromISR(target, e, pxWoken);
    }

#if (SST_EVT_POOL_NUM > 0U)
    SST_GC_FROM_ISR(e); // recycle the event if the counter drops to zero
#endif
}
#endif // (USE_ISR_API == 1)
