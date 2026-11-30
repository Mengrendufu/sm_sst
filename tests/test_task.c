#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bsp_stub.h"     // the application/BSP side kernel hooks
#include "sst.h"
#include "sst_task_attrs.h" // whitebox view of the task registry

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

#define QLEN 2U

static SST_Task taskA;
static SST_Task taskB;
static SST_Evt const *qA[QLEN];
static SST_Evt const *qB[QLEN];

static SST_Evt const evt1 = SST_EVT_INITIALIZER(1);
static SST_Evt const evt2 = SST_EVT_INITIALIZER(2);
static SST_Evt const evt3 = SST_EVT_INITIALIZER(3);
static SST_Evt const evt4 = SST_EVT_INITIALIZER(4);

static SST_Task *initMe_;
static SST_Evt const *initEvt_;
static SST_Evt const *dispatched_[8];
static unsigned int dispatchCount_;

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    initMe_ = me;
    initEvt_ = e;
}

static void handlerDispatch(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    if (dispatchCount_ < 8U) {
        dispatched_[dispatchCount_] = e;
        ++dispatchCount_;
    }
}

// drain the task queue the way a port would: get the event, then dispatch
static unsigned int runTask(SST_Task * const me) {
    unsigned int n = 0U;
    for (;;) {
        if (SST_EQueue_isEmpty(&me->eQueue)) {
            break;
        }
        SST_Evt const * const e = SST_Task_get_(me);
        (*me->dispatch)(me, e);
        ++n;
    }
    return n;
}

static void test_start(void) {
    // the init handler runs on the initial event at start time
    assert(initMe_ == &taskA);
    assert(initEvt_ == &evt1);

    // the port receives the whole composite priority, while the SST task
     // registry uses the low byte only
    assert(SST_portPrio_ == SST_PRIO(1U, 24U));
    assert((uint8_t)taskA.prio == 1U);

    assert(SST_Task_getQueueUse(1U) == 0U);
    assert(SST_Task_getQueueFree(1U) == (QLEN + 1U));
    assert(SST_Task_getQueueMin(1U) == (QLEN + 1U));
    assert(faultCount == 0U);
}

// the initial event is optional: NULL means the AO gets no parameter
static void test_start_no_initial(void) {
    static SST_Evt const *qC[QLEN];
    static SST_Task taskC;

    SST_Task_ctor(&taskC, handlerInit, handlerDispatch);
    SST_Task_start(&taskC, SST_PRIO(4U, 0U), qC, QLEN,
                   (SST_Evt const *)0);

    assert(initMe_ == &taskC);
    assert(initEvt_ == (SST_Evt const *)0);
    assert(SST_Task_getQueueUse(4U) == 0U);
    assert(faultCount == 0U);

    SST_Task_unregister_(&taskC); // free the priority for the later tests
}

static void test_post_get(void) {
    unsigned int const faults = faultCount;

    SST_Task_post(&taskA, &evt2);
    SST_Task_post(&taskA, &evt3);
    SST_Task_post(&taskA, &evt4);
    assert(SST_Task_getQueueUse(1U) == 3U);
    assert(SST_Task_getQueueMin(1U) == 0U);

    dispatchCount_ = 0U;
    assert(runTask(&taskA) == 3U);
    assert(dispatchCount_ == 3U);
    assert(dispatched_[0] == &evt2);
    assert(dispatched_[1] == &evt3);
    assert(dispatched_[2] == &evt4);
    assert(SST_Task_getQueueUse(1U) == 0U);
    assert(faultCount == faults);
}

static void test_post_full(void) {
    unsigned int const faults = faultCount;

    // fill the queue
    SST_Task_post(&taskA, &evt2);
    SST_Task_post(&taskA, &evt3);
    SST_Task_post(&taskA, &evt4);
    assert(SST_Task_getQueueUse(1U) == 3U);

    // a full task queue is a contract violation (fatal in the real system);
     // the queue must stay intact
    SST_Task_post(&taskA, &evt1);
    assert(faultCount == (faults + 1U));
    assert(SST_Task_getQueueUse(1U) == 3U);

    // the LIFO posting of the task carries the same fatal policy
    SST_Task_postLIFO(&taskA, &evt1);
    assert(faultCount == (faults + 2U));
    assert(SST_Task_getQueueUse(1U) == 3U);

    dispatchCount_ = 0U;
    assert(runTask(&taskA) == 3U);
    assert(dispatched_[0] == &evt2);
    assert(dispatched_[2] == &evt4);
}

static void test_post_lifo(void) {
    unsigned int const faults = faultCount;

    SST_Task_post(&taskA, &evt2);
    SST_Task_post(&taskA, &evt3);
    SST_Task_postLIFO(&taskA, &evt4);

    dispatchCount_ = 0U;
    assert(runTask(&taskA) == 3U);
    assert(dispatched_[0] == &evt4); // the LIFO event goes to the front
    assert(dispatched_[1] == &evt2);
    assert(dispatched_[2] == &evt3);
    assert(faultCount == faults);
}

static void test_queue_queries(void) {
    unsigned int const faults = faultCount;

    SST_Task_post(&taskA, &evt2);
    assert(SST_Task_getQueueUse(1U) == 1U);
    assert(SST_Task_getQueueFree(1U) == ((QLEN + 1U) - 1U));
    assert(SST_Task_getQueueMin(1U) == 0U);

    dispatchCount_ = 0U;
    assert(runTask(&taskA) == 1U);
    assert(SST_Task_getQueueUse(1U) == 0U);

    // prio 0 is not a task priority (the idle is a port hook, not a task),
    // so every queue query rejects it
    fatalArmed = 1;
    if (setjmp(fatalEnv) == 0) { SST_Task_getQueueUse(0U); assert(0); }
    if (setjmp(fatalEnv) == 0) { SST_Task_getQueueFree(0U); assert(0); }
    if (setjmp(fatalEnv) == 0) { SST_Task_getQueueMin(0U); assert(0); }
    fatalArmed = 0;

    assert(faultCount == (faults + 3U));
}

static void test_handlers(void) {
    unsigned int const faults = faultCount;
    SST_Task bad;

    // a task without handlers must not be constructed: the port calls the
    // handlers blindly, so this is the last place to catch it
    SST_Task_ctor(&bad, (SST_Handler)0, handlerDispatch);
    assert(faultCount == (faults + 1U));

    // a task started with a missing handler is caught as well (the init
    // handler is valid, so the test can continue after the non-fatal fault)
    memset(&bad, 0, sizeof(bad));
    bad.init = handlerInit;
    SST_Task_start(&bad, SST_PRIO(3U, 32U), qB, QLEN, &evt1);
    assert(faultCount == (faults + 2U));
    SST_Task_unregister_(&bad);
}

static void test_register(void) {
    unsigned int const faults = faultCount;

    // an unused priority is accepted and released again
    SST_Task_ctor(&taskB, handlerInit, handlerDispatch);
    SST_Task_start(&taskB, SST_PRIO(2U, 32U), qB, QLEN, &evt1);
    assert(SST_taskAttrs_.tasks[2] == &taskB);
    SST_Task_unregister_(&taskB);
    assert(SST_taskAttrs_.tasks[2] == (SST_Task *)0);

    // unregistering a task that is not registered is a violation
    SST_Task_unregister_(&taskB);
    assert(faultCount == (faults + 1U));

    // a priority already in use must not be taken again (NOTE: a DBC fault
     // is fatal in the real system, so this test runs last)
    SST_Task_ctor(&taskB, handlerInit, handlerDispatch);
    SST_Task_start(&taskB, SST_PRIO(1U, 32U), qB, QLEN, &evt1);
    assert(faultCount == (faults + 2U));
}

static jmp_buf idleEnv;
static unsigned int idleCount;

static void onIdleHook(void) {
    ++idleCount;
    if (idleCount == 3U) {
        longjmp(idleEnv, 1);
    }
}

static void test_kernel_run(void) {
    SST_bspOnIdleFn_ = onIdleHook;
    idleCount = 0U;
    if (setjmp(idleEnv) == 0) {
        (void)SST_Kernel_run();
        assert(0); // SST_Kernel_run() must not return
    }
    assert(idleCount == 3U);
    SST_bspOnIdleFn_ = (void (*)(void))0;
}

int main(void) {
    SST_Task_ctor(&taskA, handlerInit, handlerDispatch);
    SST_Task_start(&taskA, SST_PRIO(1U, 24U), qA, QLEN, &evt1);

    test_start();
    test_start_no_initial();
    test_post_get();
    test_post_full();
    test_post_lifo();
    test_queue_queries();
    test_handlers();
    test_register();
    test_kernel_run();
    return 0;
}
