//============================================================================
// Super-Simple Tasker (SST/C) generic memory pool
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
#ifndef SST_MPOOL_H_
#define SST_MPOOL_H_

#include <stdint.h>

#include "sst_port.h" // SST_MPOOL_CTR_SIZE

typedef uint16_t SST_MPoolSize;

#if (SST_MPOOL_CTR_SIZE == 1U)
typedef uint8_t SST_MPoolCtr;
#elif (SST_MPOOL_CTR_SIZE == 2U)
typedef uint16_t SST_MPoolCtr;
#else
#error "SST_MPOOL_CTR_SIZE must be 1U or 2U"
#endif

#define SST_MPOOL_EL(type_) \
    struct { void *sto_[((sizeof(type_) - 1U) / sizeof(void *)) + 1U]; }

typedef struct SST_MPool {
    void **start;
    void **end;
    void **freeHead;
    SST_MPoolSize blockSize;
    SST_MPoolCtr nTot;
    SST_MPoolCtr nFree;
    SST_MPoolCtr nMin;
} SST_MPool;

void SST_MPool_init(SST_MPool * const me,
                    void * const poolSto,
                    uint32_t const poolSize,
                    uint16_t const blockSize);
void *SST_MPool_get(SST_MPool * const me);
void SST_MPool_put(SST_MPool * const me, void * const block);

// NOTE: the "_" functions below do NOT apply the critical section -- the
// caller must already hold it. They exist for the ISR-side event pool
// operations, which use the port's ISR critical section instead.
void *SST_MPool_get_(SST_MPool * const me);
void SST_MPool_put_(SST_MPool * const me, void * const block);

uint16_t SST_MPool_getUse(SST_MPool const * const me);
uint16_t SST_MPool_getFree(SST_MPool const * const me);
uint16_t SST_MPool_getMin(SST_MPool const * const me);
SST_MPoolSize SST_MPool_getBlockSize(SST_MPool const * const me);

#endif // SST_MPOOL_H_
