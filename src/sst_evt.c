//============================================================================
// Super-Simple Tasker (SST/C) event topology and orchestrator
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
#include "sst_evt.h"        // event topology and orchestrator
#include "sst_port.h"       // SST port (critical section)
#include "sst_evt_attrs.h"  // SST event orchestrator attributes
#include "dbc_assert.h"     // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_evt") // for DBC assertions in this module

//............................................................................
void SST_Evt_ctor(SST_Evt * const me, SST_Signal const sig) {
    DBC_REQUIRE(100, me != (SST_Evt *)0);

    me->sig = sig;
#if (SST_EVT_POOL_NUM > 0U)
    me->poolId = 0U; // not a pool event
    me->refCtr = 0U; // reference counter starts at 0
#endif // (SST_EVT_POOL_NUM > 0U)
}

//============================================================================
#if (SST_EVT_POOL_NUM > 0U)

//............................................................................
void SST_Evt_refCtr_inc_(SST_Evt const * const me) {
    // NOTE: must be called *inside* a critical section

    // the event must belong to one of the initialized event pools
    DBC_REQUIRE(150,
                (0U < me->poolId) && (me->poolId <= SST_evtAttrs_.maxPool));

    // the event reference count must not overflow
    DBC_REQUIRE(200, me->refCtr < 0xFFU);

    SST_Evt * const mut_me = (SST_Evt *)me; // cast 'const' away
    ++mut_me->refCtr;
}
//............................................................................
void SST_Evt_refCtr_dec_(SST_Evt const * const me) {
    // NOTE: must be called *inside* a critical section

    // the event reference count must be positive
    DBC_REQUIRE(300, me->refCtr > 0U);

    SST_Evt * const mut_me = (SST_Evt *)me; // cast 'const' away
    --mut_me->refCtr;
}
//............................................................................
void SST_EvtPool_init(void * const poolSto,
                      uint32_t const poolSize,
                      uint16_t const evtSize)
{
    uint8_t const poolId = SST_evtAttrs_.maxPool;

    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // the maximum of initialized pools must be in the configured range
    DBC_REQUIRE(100, poolId < SST_EVT_POOL_NUM);

    if (poolId > 0U) { // any event pools already initialized?
        // event pools must be initialized in the increasing order of their
        // event sizes
        DBC_REQUIRE(110,
                    SST_MPool_getBlockSize(&SST_evtAttrs_.pools[poolId - 1U])
                        < evtSize);
    }
    SST_evtAttrs_.maxPool = (uint8_t)(poolId + 1U); // one more pool

    SST_PORT_CRIT_EXIT();

    SST_MPool_init(&SST_evtAttrs_.pools[poolId], poolSto, poolSize, evtSize);
}
//............................................................................
//............................................................................
// the 1-based id of the pool that fits evtSize, or (maxPool + 1) after the
// assertion below if no initialized pool fits
//
// NOTE: no critical section -- the event pools are initialized once, before
// any task or ISR can allocate from them (see SST_EvtPool_init())
static uint8_t SST_EvtPool_select_(uint16_t const evtSize) {
    uint8_t const maxPool = SST_evtAttrs_.maxPool;

    // the maximum # of initialized pools must be in the configured range
    DBC_REQUIRE(610, maxPool <= SST_EVT_POOL_NUM);

    // find the pool that fits the requested event size...
    uint8_t poolId = 0U; // zero-based poolId initially
    for (; poolId < maxPool; ++poolId) {
        if (
            evtSize <= SST_MPool_getBlockSize(&SST_evtAttrs_.pools[poolId])
        ) {
            break; // event pool found
        }
    }

    // the requested event size must fit in one of the initialized pools
    DBC_ASSERT(620, poolId < maxPool);

    return (uint8_t)(poolId + 1U); // convert to a 1-based poolId
}
//............................................................................
SST_Evt *SST_Evt_new_(uint16_t const evtSize, SST_Signal const sig) {
    uint8_t const poolId = SST_EvtPool_select_(evtSize);

    SST_Evt * const e =
        (SST_Evt *)SST_MPool_get(&SST_evtAttrs_.pools[poolId - 1U]);

    // an exhausted pool is a contract violation -- most frequently caused by
    // an event leak in the application
    DBC_REQUIRE(630, e != (SST_Evt *)0);

    e->sig    = sig;  // set the signal
    e->poolId = poolId;
    e->refCtr = 0U;   // the reference count starts at 0

    return e;
}
//............................................................................
#if (USE_ISR_POOL_API == 1)
SST_Evt *SST_Evt_newFromISR_(uint16_t const evtSize, SST_Signal const sig) {
    uint8_t const poolId = SST_EvtPool_select_(evtSize);

    SST_PORT_CRIT_STAT_ISR
    SST_PORT_CRIT_ENTRY_ISR();

    SST_Evt * const e =
        (SST_Evt *)SST_MPool_get_(&SST_evtAttrs_.pools[poolId - 1U]);

    SST_PORT_CRIT_EXIT_ISR();

    // an exhausted pool is a contract violation (see SST_Evt_new_())
    DBC_REQUIRE(640, e != (SST_Evt *)0);

    e->sig    = sig;  // set the signal
    e->poolId = poolId;
    e->refCtr = 0U;   // the reference count starts at 0

    return e;
}
#endif // (USE_ISR_POOL_API == 1)
//............................................................................
void SST_Evt_gc(SST_Evt const * const e) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(700, e != (SST_Evt const *)0);

    uint8_t const poolId = e->poolId;
    if (poolId != 0U) { // is it a pool event (mutable)?
        if (e->refCtr > 1U) { // isn't this the last reference?
            SST_Evt_refCtr_dec_(e); // decrement the reference counter
            SST_PORT_CRIT_EXIT();
        }
        else { // this is the last reference to this event, recycle it
            DBC_ASSERT(750, poolId <= SST_evtAttrs_.maxPool);

            SST_PORT_CRIT_EXIT();

            // NOTE: casting 'const' away is legit because 'e' is a pool event
            SST_MPool_put(&SST_evtAttrs_.pools[poolId - 1U], (SST_Evt *)e);
        }
    }
    else {
        SST_PORT_CRIT_EXIT();
    }
}
//............................................................................
#if (USE_ISR_POOL_API == 1)
void SST_Evt_gcFromISR(SST_Evt const * const e) {
    DBC_REQUIRE(800, e != (SST_Evt const *)0);

    SST_PORT_CRIT_STAT_ISR
    SST_PORT_CRIT_ENTRY_ISR();

    uint8_t const poolId = e->poolId;
    if (poolId != 0U) { // is it a pool event (mutable)?
        if (e->refCtr > 1U) { // isn't this the last reference?
            SST_Evt_refCtr_dec_(e); // decrement the reference counter
        }
        else { // this is the last reference to this event, recycle it
            DBC_ASSERT(850, poolId <= SST_evtAttrs_.maxPool);

            // NOTE: SST_MPool_put_() does not lock, so it is safe to call it
            // inside the ISR critical section; casting 'const' away is legit
            // because 'e' is a pool event
            SST_MPool_put_(&SST_evtAttrs_.pools[poolId - 1U], (SST_Evt *)e);
        }
    }

    SST_PORT_CRIT_EXIT_ISR();
}
#endif // (USE_ISR_POOL_API == 1)
//............................................................................
uint16_t SST_EvtPool_getMaxBlockSize(void) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    uint8_t const maxPool = SST_evtAttrs_.maxPool;

    // the maximum # of initialized pools must be in the configured range
    DBC_REQUIRE(210, (0U < maxPool) && (maxPool <= SST_EVT_POOL_NUM));

    uint16_t const maxSize =
        (uint16_t)SST_MPool_getBlockSize(&SST_evtAttrs_.pools[maxPool - 1U]);

    SST_PORT_CRIT_EXIT();

    return maxSize;
}
//............................................................................
uint16_t SST_EvtPool_getUse(uint8_t const poolId) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    // the queried poolId must be one of the initialized pools or 0
    DBC_REQUIRE(320, poolId <= SST_evtAttrs_.maxPool);

    uint16_t nUse = 0U;
    if (poolId > 0U) { // event pool number provided?
        nUse = SST_MPool_getUse(&SST_evtAttrs_.pools[poolId - 1U]);
    }
    else { // special case of poolId==0: the use of all event pools
        for (uint8_t pool = SST_evtAttrs_.maxPool; pool > 0U; --pool) {
            nUse += SST_MPool_getUse(&SST_evtAttrs_.pools[pool - 1U]);
        }
    }

    SST_PORT_CRIT_EXIT();

    return nUse;
}
//............................................................................
uint16_t SST_EvtPool_getFree(uint8_t const poolId) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(420, (0U < poolId) && (poolId <= SST_evtAttrs_.maxPool));

    uint16_t const nFree =
        SST_MPool_getFree(&SST_evtAttrs_.pools[poolId - 1U]);

    SST_PORT_CRIT_EXIT();

    return nFree;
}
//............................................................................
uint16_t SST_EvtPool_getMin(uint8_t const poolId) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(520, (0U < poolId) && (poolId <= SST_evtAttrs_.maxPool));

    uint16_t const nMin = SST_MPool_getMin(&SST_evtAttrs_.pools[poolId - 1U]);

    SST_PORT_CRIT_EXIT();

    return nMin;
}
//............................................................................
uint16_t SST_EvtPool_getBlockSize(uint8_t const poolId) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(550, (0U < poolId) && (poolId <= SST_evtAttrs_.maxPool));

    uint16_t const size =
        (uint16_t)SST_MPool_getBlockSize(&SST_evtAttrs_.pools[poolId - 1U]);

    SST_PORT_CRIT_EXIT();

    return size;
}

#endif // (SST_EVT_POOL_NUM > 0U)
