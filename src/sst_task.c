//============================================================================
// Super-Simple Tasker (SST/C) task (active object)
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
#include "sst_task.h"       // task (active object)
#include "sst_port.h"       // SST port (critical section)
#include "sst_task_attrs.h" // SST task registry attributes
#include "dbc_assert.h"     // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_task") // for DBC assertions in this module

//............................................................................
void SST_Task_ctor(SST_Task * const me,
                   SST_Handler const init,
                   SST_Handler const dispatch)
{
    //! @pre both handlers must be provided -- the ports call them blindly
    DBC_REQUIRE(150,
                (init != (SST_Handler)0) && (dispatch != (SST_Handler)0));

    me->init = init;
    me->dispatch = dispatch;
}
//............................................................................
void SST_Task_start(SST_Task * const me,
                    SST_TaskPrio const prio,
                    SST_Evt const ** const qSto, uint16_t const qLen,
                    SST_Evt const * const ie)
{
    //! @pre
    // - the SST priority (the low byte of the composite priority) must be
    //   greater than zero and must fit in the task registry
    // - the queue storage and length must be provided
    //
    // NOTE: the initial event 'ie' is optional -- it is the initialization
    // parameter handed to the init handler, so (SST_Evt const *)0 means "this
    // AO needs none". Anything else is the AO's own contract with its caller.
    //
    // NOTE: when SST_TaskPrio is wider than 8 bits (mixed host RTOS), only
    // the low byte is the SST logical priority; the high byte is owned by the
    // port / host framework.
    uint8_t const sstPrio = (uint8_t)prio; // low byte = SST priority
    DBC_REQUIRE(200, (0U < sstPrio) &&
                     (sstPrio <= SST_MAX_TASK) &&
                     (qSto != (SST_Evt const **)0) &&
                     (qLen > 0U));

    //! @pre the task must have been constructed (the ports dispatch blindly)
    DBC_REQUIRE(230,
                (me->init != (SST_Handler)0) &&
                (me->dispatch != (SST_Handler)0));

    SST_Task_setPrio(me, prio);   // port-specific priority assignment
    SST_Task_register_(me);       // publish the task in the registry
    SST_EQueue_init(&me->eQueue, qSto, qLen);

    (*me->init)(me, ie); // NOTE: virtual call
}
//............................................................................
void SST_Task_post(SST_Task * const me, SST_Evt const * const e) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(100, e != (SST_Evt const *)0);

    //! @pre the task queue must not overflow
    DBC_REQUIRE(120, me->eQueue.nFree != 0U);

    bool const wasEmpty = SST_EQueue_isEmpty(&me->eQueue); // before the post
    (void)SST_EQueue_insert_(&me->eQueue, e);
    if (wasEmpty) { // was the task queue empty before the post?
        SST_TASK_NOTIFY_(me); // notify the task
    }

    SST_PORT_CRIT_EXIT();
}
//............................................................................
void SST_Task_postLIFO(SST_Task * const me, SST_Evt const * const e) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(250, e != (SST_Evt const *)0);

    //! @pre the task queue must not overflow
    DBC_REQUIRE(260, me->eQueue.nFree != 0U);

    bool const wasEmpty = SST_EQueue_isEmpty(&me->eQueue); // before the post
    (void)SST_EQueue_insertLIFO_(&me->eQueue, e);
    if (wasEmpty) { // was the task queue empty before the post?
        SST_TASK_NOTIFY_(me); // notify the task
    }

    SST_PORT_CRIT_EXIT();
}
#if (USE_ISR_API == 1)
//............................................................................
void SST_Task_postFromISR(SST_Task * const me, SST_Evt const * const e,
                          SST_Woken * const pxWoken)
{
    DBC_REQUIRE(270, (me != (SST_Task *)0) && (e != (SST_Evt const *)0) &&
                     (pxWoken != (SST_Woken *)0));
    *pxWoken = 0U;

    SST_PORT_CRIT_STAT_ISR
    SST_PORT_CRIT_ENTRY_ISR();

    //! @pre the task queue must not overflow
    DBC_REQUIRE(280, me->eQueue.nFree != 0U);

    bool const wasEmpty = SST_EQueue_isEmpty(&me->eQueue); // before the post
    (void)SST_EQueue_insert_(&me->eQueue, e);
    if (wasEmpty) { // was the task queue empty before the post?
        SST_TASK_NOTIFY_FROM_ISR_(me, pxWoken); // wake the task on ISR exit
    }

    SST_PORT_CRIT_EXIT_ISR();
}
#endif // (USE_ISR_API == 1)
//............................................................................
SST_Evt const *SST_Task_get_(SST_Task * const me) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // wait for an event to arrive (depends on the SST port)
    SST_TASK_WAIT_(me);

    SST_Evt const * const e = SST_EQueue_remove_(&me->eQueue);

    // the task queue must not be empty
    DBC_REQUIRE(310, e != (SST_Evt const *)0);

    SST_PORT_CRIT_EXIT();

    return e;
}
//............................................................................
void SST_Task_register_(SST_Task * const me) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    uint8_t const p = (uint8_t)me->prio;

    // the SST task priority must be in range
    DBC_REQUIRE(400, (0U < p) && (p <= SST_MAX_TASK));

    // the task must NOT be registered already
    DBC_REQUIRE(410, SST_taskAttrs_.tasks[p] == (SST_Task *)0);

    SST_taskAttrs_.tasks[p] = me; // register the task at the SST priority

    SST_PORT_CRIT_EXIT();
}
//............................................................................
void SST_Task_unregister_(SST_Task * const me) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    uint8_t const p = (uint8_t)me->prio;

    // the SST task priority must be in range
    DBC_REQUIRE(450, (0U < p) && (p <= SST_MAX_TASK));

    // this task must be registered at the SST priority p
    DBC_REQUIRE(460, me == SST_taskAttrs_.tasks[p]);

    SST_taskAttrs_.tasks[p] = (SST_Task *)0; // free the priority level

    SST_PORT_CRIT_EXIT();
}
//............................................................................
uint16_t SST_Task_getQueueUse(uint8_t const prio) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(500, (0U < prio) && (prio <= SST_MAX_TASK));

    SST_Task const * const t = SST_taskAttrs_.tasks[prio];
    // the task must be registered (started)
    DBC_REQUIRE(510, t != (SST_Task const *)0);

    // NOTE: SST_EQueue_getUse() does NOT apply a critical section
    uint16_t const nUse = SST_EQueue_getUse(&t->eQueue);

    SST_PORT_CRIT_EXIT();

    return nUse;
}
//............................................................................
uint16_t SST_Task_getQueueFree(uint8_t const prio) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(600, (0U < prio) && (prio <= SST_MAX_TASK));

    SST_Task const * const t = SST_taskAttrs_.tasks[prio];
    // the task must be registered (started)
    DBC_REQUIRE(610, t != (SST_Task const *)0);

    // the critical section prevents an asynchronous change of the count
    uint16_t const nFree = (uint16_t)t->eQueue.nFree;

    SST_PORT_CRIT_EXIT();

    return nFree;
}
//............................................................................
uint16_t SST_Task_getQueueMin(uint8_t const prio) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(700, (0U < prio) && (prio <= SST_MAX_TASK));

    SST_Task const * const t = SST_taskAttrs_.tasks[prio];
    // the task must be registered (started)
    DBC_REQUIRE(710, t != (SST_Task const *)0);

    // the critical section prevents an asynchronous change of the count
    uint16_t const nMin = (uint16_t)t->eQueue.nMin;

    SST_PORT_CRIT_EXIT();

    return nMin;
}
