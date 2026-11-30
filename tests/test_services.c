#include <assert.h>
#include <stdint.h>

#include "sst.h"

static unsigned int faultCount;

void DBC_fault_handler(char const *module, int label) {
    (void)module;
    (void)label;
    ++faultCount;
}

#define QLEN 4U

static SST_Task taskA;
static SST_Task taskB;
static SST_Evt const *qA[QLEN];
static SST_Evt const *qB[QLEN];

#define SIG_TICK  10U
#define SIG_PUB   12U

static SST_Evt const ie = SST_EVT_INITIALIZER(0); // initial event

static unsigned int nA_;
static unsigned int nB_;

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void handlerA(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
    ++nA_;
}

static void handlerB(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
    ++nB_;
}

static void startTasks(void) {
    SST_Task_ctor(&taskA, handlerInit, handlerA);
    SST_Task_start(&taskA, SST_PRIO(1U, 24U), qA, QLEN, &ie);
    SST_Task_ctor(&taskB, handlerInit, handlerB);
    SST_Task_start(&taskB, SST_PRIO(2U, 20U), qB, QLEN, &ie);
}

// -- TimeEvt --------------------------------------------------------------
static void test_time_evt_one_shot(void) {
    SST_TimeEvt te;
    SST_TimeEvt_ctor(&te, SIG_TICK, &taskA);

    SST_TimeEvt_arm(&te, 2U, 0U); // one-shot, 2 ticks
    SST_TimeEvt_tick();
    assert(SST_Task_getQueueUse(1U) == 0U);
    SST_TimeEvt_tick();           // expires
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_get_(&taskA) == &te.super);

    SST_TimeEvt_tick();           // a one-shot time event auto-disarms
    assert(SST_Task_getQueueUse(1U) == 0U);
    assert(!SST_TimeEvt_disarm(&te));
    assert(faultCount == 0U);
}

static void test_time_evt_periodic(void) {
    SST_TimeEvt te;
    SST_TimeEvt_ctor(&te, SIG_TICK, &taskA);

    SST_TimeEvt_arm(&te, 1U, 2U); // periodic, 2 ticks
    SST_TimeEvt_tick();           // expires at once, rearm to 2
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_get_(&taskA) == &te.super);

    SST_TimeEvt_tick();           // 2 -> 1
    assert(SST_Task_getQueueUse(1U) == 0U);
    SST_TimeEvt_tick();           // expires again
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_get_(&taskA) == &te.super);

    assert(SST_TimeEvt_disarm(&te));
    SST_TimeEvt_tick();           // late tick drops the disarmed event
    assert(SST_Task_getQueueUse(1U) == 0U);

    // an armed time event is linked again after the late tick
    SST_TimeEvt_arm(&te, 1U, 0U);
    SST_TimeEvt_tick();
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_get_(&taskA) == &te.super);
    assert(faultCount == 0U);
}

// signal 0 is an ordinary signal: no value is reserved in the core
static void test_time_evt_sig_zero(void) {
    SST_TimeEvt te;
    SST_TimeEvt_ctor(&te, 0U, &taskA);

    SST_TimeEvt_arm(&te, 1U, 0U); // one-shot, expires on this tick
    SST_TimeEvt_tick();
    assert(SST_Task_getQueueUse(1U) == 1U);

    SST_Evt const * const e = SST_Task_get_(&taskA);
    assert(e == &te.super);
    assert(e->sig == 0U);
    assert(faultCount == 0U);
}

// -- Defer ----------------------------------------------------------------
static SST_EQueue deferQ;
static SST_Evt const *dqSto[2U];

static void test_defer_recall(void) {
    SST_EQueue_init(&deferQ, dqSto, 2U);

    SST_Evt * const e = SST_NEW(SST_Evt, 20U);
    assert(e != (SST_Evt *)0);
    assert(e->refCtr == 0U);

    assert(SST_Task_defer(&taskA, &deferQ, e));
    assert(e->refCtr == 1U);   // owned by the deferred queue
    assert(SST_Task_getQueueUse(1U) == 0U);

    assert(SST_Task_recall(&taskA, &deferQ));
    assert(e->refCtr == 1U);   // ownership moved to the task queue
    assert(SST_Task_getQueueUse(1U) == 1U);

    assert(SST_Task_get_(&taskA) == e);
    SST_GC(e);
    assert(SST_EvtPool_getUse(1U) == 0U);

    assert(!SST_Task_recall(&taskA, &deferQ)); // nothing left to recall
    assert(faultCount == 0U);
}

static void test_flush_deferred(void) {
    SST_EQueue_init(&deferQ, dqSto, 2U);

    SST_Evt * const e1 = SST_NEW(SST_Evt, 21U);
    SST_Evt * const e2 = SST_NEW(SST_Evt, 22U);
    assert(SST_Task_defer(&taskA, &deferQ, e1));
    assert(SST_Task_defer(&taskA, &deferQ, e2));
    assert(SST_EvtPool_getUse(1U) == 2U);

    assert(SST_Task_flushDeferred(&taskA, &deferQ, 5U) == 2U);
    assert(SST_EvtPool_getUse(1U) == 0U);
    assert(SST_Task_flushDeferred(&taskA, &deferQ, 5U) == 0U);
    assert(faultCount == 0U);
}

// -- Publish_Subscribe ----------------------------------------------------
static SST_SubscrSet subscrSto[16U];

static void test_pubsub(void) {
    SST_PubSub_init(subscrSto, 16U);
    SST_PubSub_subscribe(&taskA, SIG_PUB);
    SST_PubSub_subscribe(&taskB, SIG_PUB);

    SST_Evt * const e = SST_NEW(SST_Evt, SIG_PUB);
    SST_PubSub_publish(e);

    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_getQueueUse(2U) == 1U);
    assert(e->refCtr == 2U);   // one reference per subscriber queue

    SST_Evt const * const ea = SST_Task_get_(&taskA);
    SST_Evt const * const eb = SST_Task_get_(&taskB);
    assert(ea == e);
    assert(eb == e);

    SST_GC(ea);
    assert(e->refCtr == 1U);
    SST_GC(eb);
    assert(SST_EvtPool_getUse(1U) == 0U);

    SST_PubSub_unsubscribe(&taskB, SIG_PUB);
    SST_Evt * const e2 = SST_NEW(SST_Evt, SIG_PUB);
    SST_PubSub_publish(e2);
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_getQueueUse(2U) == 0U);
    SST_GC(SST_Task_get_(&taskA));
    assert(SST_EvtPool_getUse(1U) == 0U);

    // publishing without any subscriber still recycles the event
    SST_PubSub_unsubscribe(&taskA, SIG_PUB);
    SST_Evt * const e3 = SST_NEW(SST_Evt, SIG_PUB);
    SST_PubSub_publish(e3);
    assert(SST_Task_getQueueUse(1U) == 0U);
    assert(SST_EvtPool_getUse(1U) == 0U);
    assert(faultCount == 0U);

    // signal 0 is an ordinary signal: subscribe, publish, receive
    SST_PubSub_subscribe(&taskA, 0U);
    SST_Evt const zero = SST_EVT_INITIALIZER(0);
    SST_PubSub_publish(&zero);
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_get_(&taskA) == &zero);
    SST_PubSub_unsubscribe(&taskA, 0U);
    assert(faultCount == 0U);
}

// an event pool with 16-byte blocks is enough for all tests above
static uint8_t poolSto[4U * 16U];

int main(void) {
    SST_EvtPool_init(poolSto, sizeof(poolSto), 16U);
    startTasks();

    test_time_evt_one_shot();
    test_time_evt_periodic();
    test_time_evt_sig_zero();
    test_defer_recall();
    test_flush_deferred();
    test_pubsub();

    assert(nA_ == 0U); // the services never dispatch by themselves
    assert(nB_ == 0U);
    return 0;
}
