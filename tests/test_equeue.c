#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "sst.h"
#include "sst_equeue.h"

static unsigned int faultCount;

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    ++faultCount;
}

#define QLEN 2U

static SST_Evt const *qSto[QLEN];

static SST_Evt const evtA = SST_EVT_INITIALIZER(1);
static SST_Evt const evtB = SST_EVT_INITIALIZER(2);
static SST_Evt const evtC = SST_EVT_INITIALIZER(3);
static SST_Evt const evtD = SST_EVT_INITIALIZER(4);

static void test_init(void) {
    SST_EQueue q;
    SST_EQueue_init(&q, qSto, QLEN);

    assert(SST_EQueue_isEmpty(&q));
    assert(SST_EQueue_getUse(&q) == 0U);
    // qLen events + the front event slot
    assert(SST_EQueue_getFree(&q) == (QLEN + 1U));
    assert(SST_EQueue_getMin(&q) == (QLEN + 1U));
    assert(SST_EQueue_get(&q) == (SST_Evt const *)0);
    assert(SST_EQueue_getUse(&q) == 0U);
    assert(faultCount == 0U);
}

static void test_bad_init(void) {
    unsigned int const faults = faultCount;
    SST_EQueue q;

    // a zero-length queue has no user in SST, so it is a contract violation
    SST_EQueue_init(&q, qSto, 0U);
    assert(faultCount == (faults + 1U));

    // ... and so is a queue without storage
    SST_EQueue_init(&q, (SST_Evt const **)0, QLEN);
    assert(faultCount == (faults + 2U));
}

static void test_fifo(void) {
    SST_EQueue q;
    unsigned int const faults = faultCount;
    SST_EQueue_init(&q, qSto, QLEN);

    assert(SST_EQueue_enFIFO(&q, &evtA));
    assert(SST_EQueue_enFIFO(&q, &evtB));
    assert(SST_EQueue_enFIFO(&q, &evtC));

    // full: qLen + 1 entries, a further post is refused
    assert(!SST_EQueue_enFIFO(&q, &evtD));
    assert(SST_EQueue_getUse(&q) == (QLEN + 1U));
    assert(!SST_EQueue_isEmpty(&q));

    assert(SST_EQueue_get(&q) == &evtA);
    assert(SST_EQueue_get(&q) == &evtB);
    assert(SST_EQueue_get(&q) == &evtC);
    assert(SST_EQueue_get(&q) == (SST_Evt const *)0);
    assert(SST_EQueue_isEmpty(&q));

    // the sticky high-water mark remembers the full queue
    assert(SST_EQueue_getMin(&q) == 0U);
    assert(SST_EQueue_getFree(&q) == (QLEN + 1U));

    // a static event carries no reference count
    assert(evtA.refCtr == 0U);
    assert(faultCount == faults);
}

static void test_lifo(void) {
    SST_EQueue q;
    unsigned int const faults = faultCount;
    SST_EQueue_init(&q, qSto, QLEN);

    assert(SST_EQueue_enFIFO(&q, &evtA));
    assert(SST_EQueue_enFIFO(&q, &evtB));
    assert(SST_EQueue_enLIFO(&q, &evtC));

    assert(SST_EQueue_get(&q) == &evtC); // LIFO event out first
    assert(SST_EQueue_get(&q) == &evtA);
    assert(SST_EQueue_get(&q) == &evtB);
    assert(SST_EQueue_isEmpty(&q));

    // the queue only reports that it is full; whether that is fatal is the
    // policy of the caller (SST_Task_postLIFO makes it fatal)
    assert(SST_EQueue_enFIFO(&q, &evtA));
    assert(SST_EQueue_enFIFO(&q, &evtB));
    assert(SST_EQueue_enFIFO(&q, &evtC));
    assert(!SST_EQueue_enLIFO(&q, &evtD));
    assert(faultCount == faults);

    // the queue is still intact after the refused LIFO post
    assert(SST_EQueue_get(&q) == &evtA);
    assert(SST_EQueue_get(&q) == &evtB);
    assert(SST_EQueue_get(&q) == &evtC);
    assert(SST_EQueue_isEmpty(&q));
}

static void test_ring_order(void) {
    SST_EQueue q;
    unsigned int const faults = faultCount;
    SST_EQueue_init(&q, qSto, QLEN);

    // wrap the ring buffer several times and keep the FIFO order
    for (uint16_t round = 0U; round < 3U; ++round) {
        assert(SST_EQueue_enFIFO(&q, &evtA));
        assert(SST_EQueue_enFIFO(&q, &evtB));
        assert(SST_EQueue_get(&q) == &evtA);
        assert(SST_EQueue_enFIFO(&q, &evtC));
        assert(SST_EQueue_get(&q) == &evtB);
        assert(SST_EQueue_get(&q) == &evtC);
        assert(SST_EQueue_isEmpty(&q));
    }
    assert(faultCount == faults);
}

int main(void) {
    test_init();
    test_bad_init();
    test_fifo();
    test_lifo();
    test_ring_order();
    return 0;
}
