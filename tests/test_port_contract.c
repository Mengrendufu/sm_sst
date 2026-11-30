#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "sst.h"

static unsigned int faultCount;

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    ++faultCount;
}

#define QLEN 4U

static SST_Task taskA;
static SST_Evt const *qA[QLEN];

static SST_Evt const ie = SST_EVT_INITIALIZER(0);
static SST_Evt const evt1 = SST_EVT_INITIALIZER(1);
static SST_Evt const evt2 = SST_EVT_INITIALIZER(2);
static SST_Evt const evt3 = SST_EVT_INITIALIZER(3);

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void handlerDispatch(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

// the wake-up contract: exactly one notify per empty -> non-empty transition
// of the task queue, never one per posted event
static void test_notify_is_edge_triggered(void) {
    unsigned int const faults = faultCount;

    SST_Task_post(&taskA, &evt1);
    SST_Task_post(&taskA, &evt2);
    SST_Task_post(&taskA, &evt3);

    assert(SST_Task_getQueueUse(1U) == 3U);
    assert(taskA.sigCount == 1U); // one wake-up for the whole burst
    assert(faultCount == faults);
}

// one wake-up plus the queue state is enough to drain the whole burst
static void test_one_wakeup_drains_the_queue(void) {
    unsigned int const faults = faultCount;

    assert(mockWake_(&taskA) == 1U); // the AO thread wakes up here
    assert(taskA.sigCount == 0U);

    assert(SST_Task_get_(&taskA) == &evt1);
    assert(SST_Task_get_(&taskA) == &evt2);
    assert(SST_Task_get_(&taskA) == &evt3);

    assert(SST_Task_getQueueUse(1U) == 0U);
    assert(mockWaitWithoutSignal_ == 0U); // no wait without a wake-up
    assert(faultCount == faults);
}

// after the queue drained, the next post notifies again (the trigger re-arms)
static void test_notify_rearms_after_drain(void) {
    unsigned int const faults = faultCount;

    SST_Task_post(&taskA, &evt1);
    assert(taskA.sigCount == 1U);
    assert(mockWake_(&taskA) == 1U);
    assert(SST_Task_get_(&taskA) == &evt1);
    assert(SST_Task_getQueueUse(1U) == 0U);

    assert(faultCount == faults);
}

// taking an event from an empty queue has no wake-up behind it: a real port
// would block forever, which is the contract violation this test pins
static void test_wait_without_wakeup(void) {
    unsigned int const faults = faultCount;

    assert(SST_Task_getQueueUse(1U) == 0U);

    (void)SST_Task_get_(&taskA); // the core waits on an empty queue

    assert(mockWaitWithoutSignal_ == 1U);
    assert(faultCount == (faults + 1U)); // sst_task:310 (empty queue)
}

int main(void) {
    SST_Task_ctor(&taskA, handlerInit, handlerDispatch);
    SST_Task_start(&taskA, (SST_TaskPrio)1U, qA, QLEN, &ie);

    test_notify_is_edge_triggered();
    test_one_wakeup_drains_the_queue();
    test_notify_rearms_after_drain();
    test_wait_without_wakeup();
    return 0;
}
