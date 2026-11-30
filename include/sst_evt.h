//============================================================================
// Super-Simple Tasker (SST/C) event topology and orchestrator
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
#ifndef SST_EVT_H_
#define SST_EVT_H_

#include <stdint.h>

#include "sst_port.h" // SST_EVT_POOL_NUM

// the configured # of event pools must fit the poolId field
#if (SST_EVT_POOL_NUM > 8U)
#error "SST_EVT_POOL_NUM must be in range 0..8"
#endif

typedef uint16_t SST_Signal;

typedef struct SST_Evt {
    SST_Signal sig;
#if (SST_EVT_POOL_NUM > 0U)
    uint8_t poolId;
    uint8_t refCtr;
#endif // SST_EVT_POOL_NUM > 0U
} SST_Evt;

#if (SST_EVT_POOL_NUM > 0U)
#define SST_EVT_INITIALIZER(sig_) { (SST_Signal)(sig_), 0U, 0U }
#else
#define SST_EVT_INITIALIZER(sig_) { (SST_Signal)(sig_) }
#endif

#define SST_EVT_DOWNCAST(EVT_, e_) ((EVT_ const *)(e_))

void SST_Evt_ctor(SST_Evt * const me, SST_Signal const sig);

#if (SST_EVT_POOL_NUM > 0U)

void SST_Evt_refCtr_inc_(SST_Evt const * const me);
void SST_Evt_refCtr_dec_(SST_Evt const * const me);

void SST_EvtPool_init(void * const poolSto,
                      uint32_t const poolSize,
                      uint16_t const evtSize);

SST_Evt *SST_Evt_new_(uint16_t const evtSize,
                      SST_Signal const sig);
void SST_Evt_gc(SST_Evt const * const e);

uint16_t SST_EvtPool_getMaxBlockSize(void);
uint16_t SST_EvtPool_getUse(uint8_t const poolId);
uint16_t SST_EvtPool_getFree(uint8_t const poolId);
uint16_t SST_EvtPool_getMin(uint8_t const poolId);
uint16_t SST_EvtPool_getBlockSize(uint8_t const poolId);

#define SST_NEW(evtT_, sig_) \
    ((evtT_ *)SST_Evt_new_((uint16_t)sizeof(evtT_), (sig_)))

#define SST_GC(e_) SST_Evt_gc((SST_Evt const *)(e_))

#if (USE_ISR_POOL_API == 1)
SST_Evt *SST_Evt_newFromISR_(uint16_t const evtSize, SST_Signal const sig);
void SST_Evt_gcFromISR(SST_Evt const * const e);

#define SST_NEW_FROM_ISR(evtT_, sig_) \
    ((evtT_ *)SST_Evt_newFromISR_((uint16_t)sizeof(evtT_), (sig_)))

#define SST_GC_FROM_ISR(e_) SST_Evt_gcFromISR((SST_Evt const *)(e_))
#endif // (USE_ISR_POOL_API == 1)

#else // (SST_EVT_POOL_NUM == 0U)

#define SST_Evt_refCtr_inc_(e_) ((void)(e_))
#define SST_Evt_refCtr_dec_(e_) ((void)(e_))
#define SST_Evt_gc(e_)          ((void)(e_))
#define SST_GC(e_)              ((void)(e_))

#endif // (SST_EVT_POOL_NUM > 0U)

#endif // SST_EVT_H_
