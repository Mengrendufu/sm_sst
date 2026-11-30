#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>

#include "sst.h"
#include "sst_evt.h"
#include "sst_equeue.h"

static unsigned int faultCount;

// the production fault handler does not return; a test that expects a fatal
// fault arms this escape instead of relying on post-assertion behaviour
static jmp_buf fatalEnv;
static int fatalArmed;

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    ++faultCount;
    if (fatalArmed != 0) {
        longjmp(fatalEnv, 1);
    }
}

// two event pools with increasing block sizes
#define POOL1_BLK 16U
#define POOL1_NUM 4U
#define POOL2_BLK 32U
#define POOL2_NUM 2U

static uint8_t pool1Sto[POOL1_NUM * POOL1_BLK];
static uint8_t pool2Sto[POOL2_NUM * POOL2_BLK];

// an event that only fits the second pool
typedef struct {
    SST_Evt super;
    uint32_t payload[6];
} BigEvt;

// an event that fits no configured pool
typedef struct {
    SST_Evt super;
    uint32_t payload[10];
} HugeEvt;

static void test_ctor(void) {
    SST_Evt e;
    SST_Evt_ctor(&e, 21);
    assert(e.sig == 21U);
    assert(e.poolId == 0U);
    assert(e.refCtr == 0U);
    assert(faultCount == 0U);
}

static void test_watermarks(void) {
    assert(SST_EvtPool_getMin(1U) == POOL1_NUM);
    assert(SST_EvtPool_getMin(2U) == POOL2_NUM);
    assert(SST_EvtPool_getBlockSize(1U) == POOL1_BLK);
    assert(SST_EvtPool_getBlockSize(2U) == POOL2_BLK);
    assert(SST_EvtPool_getMaxBlockSize() == POOL2_BLK);

    SST_Evt * const e = SST_NEW(SST_Evt, 2);
    assert(e != (SST_Evt *)0);
    assert(SST_EvtPool_getMin(1U) == (POOL1_NUM - 1U));

    SST_GC(e);
    assert(SST_EvtPool_getFree(1U) == POOL1_NUM);
    // the minimum # of free blocks is a sticky high-water mark
    assert(SST_EvtPool_getMin(1U) == (POOL1_NUM - 1U));
    assert(faultCount == 0U);
}

static void test_pool_routing(void) {
    SST_Evt * const e1 = SST_NEW(SST_Evt, 7);
    assert(e1 != (SST_Evt *)0);
    assert(e1->sig == 7U);
    assert(e1->poolId == 1U);   // the smallest pool that fits
    assert(e1->refCtr == 0U);

    BigEvt * const e2 = SST_NEW(BigEvt, 9);
    assert(e2 != (BigEvt *)0);
    assert(e2->super.sig == 9U);
    assert(e2->super.poolId == 2U); // only the second pool fits
    assert(e2->super.refCtr == 0U);

    assert(SST_EvtPool_getUse(1U) == 1U);
    assert(SST_EvtPool_getUse(2U) == 1U);
    assert(SST_EvtPool_getFree(1U) == (POOL1_NUM - 1U));
    assert(SST_EvtPool_getFree(2U) == (POOL2_NUM - 1U));

    SST_GC(e1);
    SST_GC(e2);
    assert(SST_EvtPool_getUse(0U) == 0U); // the use of all pools
    assert(faultCount == 0U);
}

static void test_ref_ctr(void) {
    SST_Evt * const e = SST_NEW(SST_Evt, 1);
    assert(e != (SST_Evt *)0);

    SST_Evt_refCtr_inc_(e); // e.g. enqueued in a second queue
    assert(e->refCtr == 1U);
    SST_Evt_refCtr_inc_(e);
    assert(e->refCtr == 2U);

    SST_GC(e); // still referenced -> just decrements
    assert(e->refCtr == 1U);
    assert(SST_EvtPool_getUse(1U) == 1U);

    SST_GC(e); // last reference -> recycled
    assert(SST_EvtPool_getUse(1U) == 0U);
    assert(faultCount == 0U);
}

static void test_pool_exhausted(void) {
    BigEvt *blk[POOL2_NUM];

    for (uint16_t i = 0U; i < POOL2_NUM; ++i) {
        blk[i] = SST_NEW(BigEvt, 4);
        assert(blk[i] != (BigEvt *)0);
    }
    assert(SST_EvtPool_getFree(2U) == 0U);

    // the pool is exhausted, which is a contract violation (fatal in the
    // real system), so the test escapes the same way
    unsigned int const faults = faultCount;
    fatalArmed = 1;
    if (setjmp(fatalEnv) == 0) {
        BigEvt * const e = SST_NEW(BigEvt, 4);
        (void)e;
        assert(0); // an exhausted pool must not return an event
    }
    fatalArmed = 0;
    assert(faultCount == (faults + 1U));
    assert(SST_EvtPool_getFree(2U) == 0U);

    for (uint16_t i = 0U; i < POOL2_NUM; ++i) {
        SST_GC(blk[i]);
    }
    assert(SST_EvtPool_getUse(0U) == 0U);
}

static void test_static_event(void) {
    unsigned int const faults = faultCount;
    SST_Evt const se = SST_EVT_INITIALIZER(11);
    assert(se.poolId == 0U);
    assert(se.refCtr == 0U);

    // a static event is never recycled
    SST_GC(&se);
    assert(SST_EvtPool_getUse(0U) == 0U);
    assert(faultCount == faults);
}

static void test_bogus_pool_id(void) {
    unsigned int const faults = faultCount;
    SST_EQueue q;
    SST_Evt const *qSto[2];
    SST_Evt bad = SST_EVT_INITIALIZER(5);

    // an event that claims a pool which does not exist must not be delivered
    bad.poolId = (uint8_t)(SST_EVT_POOL_NUM + 1U);

    SST_EQueue_init(&q, qSto, 2U);
    assert(SST_EQueue_enFIFO(&q, &bad));
    assert(faultCount == (faults + 1U));

    // NOTE: the event is not a pool event, so it must not be gc'ed
    assert(SST_EQueue_get(&q) == &bad);
}

static void test_too_large_event(void) {
    unsigned int const faults = faultCount;

    // an event larger than every configured pool is a contract violation, so
    // no pool is found and the code below the assertion stays in range only
    // for a correct configuration (the fault is fatal in the real system)
    fatalArmed = 1;
    if (setjmp(fatalEnv) == 0) {
        HugeEvt * const e = SST_NEW(HugeEvt, 1);
        (void)e;
        assert(0); // the oversized event must be fatal
    }
    fatalArmed = 0;

    assert(faultCount == (faults + 1U));
    assert(SST_EvtPool_getUse(0U) == 0U);
}

int main(void) {
    SST_EvtPool_init(pool1Sto, sizeof(pool1Sto), POOL1_BLK);
    SST_EvtPool_init(pool2Sto, sizeof(pool2Sto), POOL2_BLK);

    test_ctor();
    test_watermarks();
    test_pool_routing();
    test_ref_ctr();
    test_pool_exhausted();
    test_static_event();
    test_bogus_pool_id();
    test_too_large_event();
    return 0;
}
