//============================================================================
// Super-Simple Tasker (SST/C) generic memory pool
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
#include "sst_mpool.h"  // generic memory pool
#include "sst_port.h"   // SST port (critical section)
#include "dbc_assert.h" // Design By Contract (DBC) assertions

DBC_MODULE_NAME("sst_mpool") // for DBC assertions in this module

//............................................................................
void SST_MPool_init(SST_MPool * const me,
                    void * const poolSto,
                    uint32_t const poolSize,
                    uint16_t const blockSize)
{
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    DBC_REQUIRE(100, poolSto != (void *)0);

    // the block size must fit in SST_MPoolSize after rounding up to a whole
    // number of free links
    DBC_REQUIRE(105,
                (uint32_t)blockSize <=
                    ((uint32_t)0x10000U - (uint32_t)sizeof(void *)));

    me->start = (void **)poolSto;
    me->freeHead = me->start;

    // find the # of free links in a memory block
    me->blockSize = (SST_MPoolSize)sizeof(void *);
    uint16_t index = 1U; // index of the next block
    while (me->blockSize < (SST_MPoolSize)blockSize) {
        me->blockSize += (SST_MPoolSize)sizeof(void *);
        ++index;
    }

    // the pool buffer must fit at least one rounded-up block
    DBC_ASSERT(110, poolSize >= me->blockSize);

    // the total number of blocks must fit the SST_MPoolCtr dynamic range
#if (SST_MPOOL_CTR_SIZE == 1U)
    DBC_ASSERT(160,
               poolSize < ((uint32_t)0xFFU * (uint32_t)me->blockSize));
#elif (SST_MPOOL_CTR_SIZE == 2U)
    DBC_ASSERT(160,
               poolSize < ((uint32_t)0xFFFFU * (uint32_t)me->blockSize));
#endif // SST_MPOOL_CTR_SIZE

    // start at the head of the free list
    void **pfb = me->freeHead; // pointer to free block
    uint32_t nTot = 1U;        // the last block already in the list

    // chain all blocks together in a free-list...
    for (uint32_t size = poolSize - me->blockSize;
         size >= (uint32_t)me->blockSize;
         size -= (uint32_t)me->blockSize)
    {
        pfb[0] = &pfb[index]; // set the next link to the next free block
        pfb = (void **)pfb[0]; // advance to the next block
        ++nTot;               // one more free block in the pool
    }
    pfb[0] = (void *)0; // the last link points to NULL

    me->nTot  = (SST_MPoolCtr)nTot;
    me->nFree = me->nTot; // all blocks are free
    me->end   = pfb;      // the last block in this pool
    me->nMin  = me->nTot; // the minimum # of free blocks

    SST_PORT_CRIT_EXIT();
}
//............................................................................
void *SST_MPool_get(SST_MPool * const me) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    void * const block = SST_MPool_get_(me);

    SST_PORT_CRIT_EXIT();

    return block;
}
//............................................................................
void *SST_MPool_get_(SST_MPool * const me) {
    void *block;

    // get members into temporaries
    void **pfb = me->freeHead;      // pointer to free block
    SST_MPoolCtr nFree = me->nFree; // get member into temporary

    if (nFree > 0U) { // any free block in the pool?
        DBC_ASSERT(330, pfb != (void **)0);

        void ** const pfb_next = (void **)pfb[0]; // next free block

        --nFree; // one less free block
        if (nFree == 0U) { // is the pool becoming empty?
            // the pool is becoming empty, so the next block must be NULL
            DBC_ASSERT(350, pfb_next == (void **)0);

            me->nFree = 0U; // no more free blocks
            me->nMin  = 0U; // remember that the pool got empty
        }
        else { // the pool is NOT empty
            // the next free-block pointer must be in range
            DBC_ASSERT(360, (me->start <= pfb_next) && (pfb_next <= me->end));

            me->nFree = nFree; // update the original
            if (me->nMin > nFree) { // is this the new minimum?
                me->nMin = nFree;   // remember the minimum so far
            }
        }

        me->freeHead = pfb_next; // set the head to the next free block
        block = (void *)pfb;     // return the block
    }
    else { // don't have enough free blocks at this point
        block = (void *)0;
    }

    return block;
}
//............................................................................
void SST_MPool_put(SST_MPool * const me, void * const block) {
    SST_PORT_CRIT_STAT
    SST_PORT_CRIT_ENTRY();

    SST_MPool_put_(me, block);

    SST_PORT_CRIT_EXIT();
}
//............................................................................
void SST_MPool_put_(SST_MPool * const me, void * const block) {
    void ** const pfb = (void **)block; // pointer to the free block

    // the block returned to the pool must be valid
    DBC_REQUIRE(400, pfb != (void **)0);

    // the block must be in range of this pool (block from another pool?)
    DBC_REQUIRE(410, (me->start <= pfb) && (pfb <= me->end));

    // get members into temporaries
    void ** const freeHead = me->freeHead;
    SST_MPoolCtr nFree = me->nFree;

    // the # of free blocks must be below the total because one more block is
    // just being returned to the pool (also catches a double free once the
    // pool would overflow)
    DBC_REQUIRE(450, nFree < me->nTot);

    ++nFree; // one more free block in this pool

    me->freeHead = pfb; // set as the new head of the free list
    me->nFree    = nFree;
    pfb[0]       = freeHead; // link into the list
}
//............................................................................
uint16_t SST_MPool_getUse(SST_MPool const * const me) {
    // NOTE: no critical section, safe to call inside one
    return (uint16_t)(me->nTot - me->nFree);
}
//............................................................................
uint16_t SST_MPool_getFree(SST_MPool const * const me) {
    // NOTE: no critical section, safe to call inside one
    return (uint16_t)me->nFree;
}
//............................................................................
uint16_t SST_MPool_getMin(SST_MPool const * const me) {
    // NOTE: no critical section, safe to call inside one
    return (uint16_t)me->nMin;
}
//............................................................................
SST_MPoolSize SST_MPool_getBlockSize(SST_MPool const * const me) {
    // NOTE: no critical section, safe to call inside one
    return me->blockSize;
}
