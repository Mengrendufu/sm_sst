#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>

#include "sst.h"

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

#define QLEN 4U
#define SIG_PUB 12U

static SST_Task taskA;
static SST_Task taskB;
static SST_Evt const *qA[QLEN];
static SST_Evt const *qB[QLEN];

static SST_Evt const ie = SST_EVT_INITIALIZER(0);
static SST_Evt const evt1 = SST_EVT_INITIALIZER(1);
static SST_Evt const evt2 = SST_EVT_INITIALIZER(2);

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void handlerDispatch(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void startTasks(void) {
    SST_Task_ctor(&taskA, handlerInit, handlerDispatch);
    SST_Task_start(&taskA, SST_PRIO(1U, 24U), qA, QLEN, &ie);
    SST_Task_ctor(&taskB, handlerInit, handlerDispatch);
    SST_Task_start(&taskB, SST_PRIO(2U, 20U), qB, QLEN, &ie);
}

static void drain(SST_Task * const me) {
    while (!SST_EQueue_isEmpty(&me->eQueue)) {
        SST_GC(SST_Task_get_(me));
    }
}

static void test_post_from_isr(void) {
    unsigned int const faults = faultCount;
    SST_Woken woken = 0U;

    // an event into an empty queue must ask the port for a context switch
    SST_Task_postFromISR(&taskA, &evt1, &woken);
    assert(woken == 1U);
    assert(SST_Task_getQueueUse(1U) == 1U);

    // the second post in the same ISR must preserve the first request
    SST_Task_postFromISR(&taskA, &evt2, &woken);
    assert(woken == 1U);
    assert(SST_Task_getQueueUse(1U) == 2U);

    // a fresh ISR posting to the non-empty queue needs no switch
    woken = 0U;
    SST_Task_postFromISR(&taskA, &evt1, &woken);
    assert(woken == 0U);

    drain(&taskA);
    assert(faultCount == faults);
}

static void test_alloc_and_gc_from_isr(void) {
    unsigned int const faults = faultCount;

    SST_Evt * const e = SST_NEW_FROM_ISR(SST_Evt, 20U);
    assert(e != (SST_Evt *)0);
    assert(e->sig == 20U);
    assert(e->poolId == 1U);
    assert(e->refCtr == 0U);
    assert(SST_EvtPool_getUse(1U) == 1U);

    SST_GC_FROM_ISR(e); // the last reference: recycled
    assert(SST_EvtPool_getUse(1U) == 0U);
    assert(faultCount == faults);
}

static SST_SubscrSet subscrSto[16U];

static void test_tick_from_isr(void) {
    unsigned int const faults = faultCount;
    SST_Woken woken = 0U;
    SST_TimeEvt te;

    SST_PubSub_init(subscrSto, 16U);
    SST_TimeEvt_ctor(&te, 10U, &taskA);
    SST_TimeEvt_arm(&te, 1U, 0U); // one-shot, expires on this tick

    SST_TimeEvt_tickFromISR(&woken);
    assert(woken == 1U); // the timeout was posted into an empty queue

    // neither an idle tick nor a publication without subscribers clears it
    SST_TimeEvt_tickFromISR(&woken);
    assert(woken == 1U);
    SST_PubSub_publishFromISR(&evt1, &woken);
    assert(woken == 1U);

    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(!SST_TimeEvt_disarm(&te)); // a one-shot disarms itself
    SST_GC(SST_Task_get_(&taskA));
    assert(faultCount == faults);
}

static void test_publish_from_isr_real(void) {
    unsigned int const faults = faultCount;
    SST_Woken woken = 0U;

    SST_PubSub_init(subscrSto, 16U);
    SST_PubSub_subscribe(&taskA, SIG_PUB);
    SST_PubSub_subscribe(&taskB, SIG_PUB);

    SST_Task_post(&taskA, &evt1); // only task B's queue is empty
    SST_Evt * const e = SST_NEW_FROM_ISR(SST_Evt, SIG_PUB);
    assert(e != (SST_Evt *)0);

    SST_PubSub_publishFromISR(e, &woken);
    assert(woken == 1U); // posting to A after B must preserve B's request
    assert(SST_Task_getQueueUse(1U) == 2U);
    assert(SST_Task_getQueueUse(2U) == 1U);
    assert(e->refCtr == 2U); // one reference per subscriber queue

    assert(SST_Task_get_(&taskA) == &evt1);
    SST_Evt const * const ea = SST_Task_get_(&taskA);
    SST_Evt const * const eb = SST_Task_get_(&taskB);
    assert(ea == e);
    assert(eb == e);
    SST_GC_FROM_ISR(ea);
    assert(e->refCtr == 1U);
    SST_GC_FROM_ISR(eb);
    assert(SST_EvtPool_getUse(1U) == 0U);

    // publishing without any subscriber still recycles the event
    SST_PubSub_unsubscribe(&taskA, SIG_PUB);
    SST_PubSub_unsubscribe(&taskB, SIG_PUB);
    SST_Evt * const e2 = SST_NEW_FROM_ISR(SST_Evt, SIG_PUB);
    woken = 0U;
    SST_PubSub_publishFromISR(e2, &woken);
    assert(woken == 0U);
    assert(SST_EvtPool_getUse(1U) == 0U);

    // signal 0 is an ordinary signal, also from an ISR
    SST_PubSub_subscribe(&taskA, 0U);
    SST_Evt * const e0 = SST_NEW_FROM_ISR(SST_Evt, 0U);
    woken = 0U;
    SST_PubSub_publishFromISR(e0, &woken);
    assert(woken == 1U);
    assert(SST_Task_get_(&taskA) == e0);
    SST_GC_FROM_ISR(e0);
    SST_PubSub_unsubscribe(&taskA, 0U);
    assert(SST_EvtPool_getUse(1U) == 0U);
    assert(faultCount == faults);
}

static void test_post_from_isr_full(void) {
    unsigned int const faults = faultCount;

    for (uint8_t i = 0U; i < (QLEN + 1U); ++i) {
        SST_Woken woken = 0U;
        SST_Task_postFromISR(&taskA, &evt1, &woken);
    }
    assert(SST_Task_getQueueUse(1U) == (QLEN + 1U));

    // a full task queue is a contract violation (fatal in the real system)
    SST_Woken woken = 0U;
    fatalArmed = 1;
    if (setjmp(fatalEnv) == 0) {
        SST_Task_postFromISR(&taskA, &evt1, &woken);
        assert(0); // must not return
    }
    fatalArmed = 0;
    assert(faultCount == (faults + 1U));
    assert(SST_Task_getQueueUse(1U) == (QLEN + 1U));

    drain(&taskA);
}

static void test_alloc_from_isr_exhausted(void) {
    unsigned int const faults = faultCount;
    SST_Evt *blk[4U];

    for (uint8_t i = 0U; i < 4U; ++i) { // the pool holds four blocks
        blk[i] = SST_NEW_FROM_ISR(SST_Evt, 3U);
        assert(blk[i] != (SST_Evt *)0);
    }

    // an exhausted pool is a contract violation (fatal in the real system)
    fatalArmed = 1;
    if (setjmp(fatalEnv) == 0) {
        SST_Evt * const e = SST_NEW_FROM_ISR(SST_Evt, 3U);
        (void)e;
        assert(0); // must not return an event
    }
    fatalArmed = 0;
    assert(faultCount == (faults + 1U));

    for (uint8_t i = 0U; i < 4U; ++i) {
        SST_GC_FROM_ISR(blk[i]);
    }
    assert(SST_EvtPool_getUse(1U) == 0U);
}

static uint8_t poolSto[4U * 16U];

int main(void) {
    SST_EvtPool_init(poolSto, sizeof(poolSto), 16U);
    startTasks();

    test_post_from_isr();
    test_alloc_and_gc_from_isr();
    test_tick_from_isr();
    test_publish_from_isr_real();
    test_post_from_isr_full();
    test_alloc_from_isr_exhausted();
    return 0;
}
