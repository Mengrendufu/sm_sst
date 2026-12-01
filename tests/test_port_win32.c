#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "sst.h"

#define QLEN 4U
#define SIG_PUB 5U

static SST_Task taskA;
static SST_Task taskB;
static SST_Evt const *qA[QLEN];
static SST_Evt const *qB[QLEN];

static SST_Evt const evt1 = SST_EVT_INITIALIZER(1);
static SST_Evt const evt2 = SST_EVT_INITIALIZER(2);
static SST_Evt const pubEvt = SST_EVT_INITIALIZER(SIG_PUB);

static HANDLE doneA_;
static HANDLE doneB_;
static unsigned nA_;
static SST_Signal seqA_[QLEN];
static SST_SubscrSet subscrSto[SIG_PUB + 1U];

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    abort();
}

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void handlerA(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    assert(nA_ < QLEN);
    seqA_[nA_++] = e->sig;
    assert(ReleaseSemaphore(doneA_, 1, NULL) != 0);
}

static void handlerB(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    assert(e == &pubEvt);
    assert(ReleaseSemaphore(doneB_, 1, NULL) != 0);
}

int main(void) {
    doneA_ = CreateSemaphore(NULL, 0, QLEN, NULL);
    doneB_ = CreateSemaphore(NULL, 0, 1, NULL);
    assert(doneA_ != NULL);
    assert(doneB_ != NULL);

    SST_Task_ctor(&taskA, handlerInit, handlerA);
    SST_Task_start(&taskA, (SST_TaskPrio)1U, qA, QLEN, NULL);
    SST_Task_ctor(&taskB, handlerInit, handlerB);
    SST_Task_start(&taskB, (SST_TaskPrio)2U, qB, QLEN, NULL);

    // An AO cannot dispatch until the port opens the start latch.
    SST_Task_post(&taskA, &evt1);
    SST_Task_post(&taskA, &evt2);
    assert(WaitForSingleObject(doneA_, 50U) == WAIT_TIMEOUT);
    assert(SST_Task_getQueueUse(1U) == 2U);
    SST_portKernelStart_();

    // A queued burst drains in FIFO order, including posts made before start.
    assert(WaitForSingleObject(doneA_, 3000U) == WAIT_OBJECT_0);
    assert(WaitForSingleObject(doneA_, 3000U) == WAIT_OBJECT_0);
    assert(seqA_[0] == evt1.sig);
    assert(seqA_[1] == evt2.sig);
    assert(SST_Task_getQueueUse(1U) == 0U);

    SST_PubSub_init(subscrSto, SIG_PUB + 1U);
    SST_PubSub_subscribe(&taskA, SIG_PUB);
    SST_PubSub_subscribe(&taskB, SIG_PUB);
    SST_PubSub_publish(&pubEvt);
    assert(WaitForSingleObject(doneA_, 3000U) == WAIT_OBJECT_0);
    assert(WaitForSingleObject(doneB_, 3000U) == WAIT_OBJECT_0);
    assert(seqA_[2] == SIG_PUB);

    assert(CloseHandle(doneA_) != 0);
    assert(CloseHandle(doneB_) != 0);
    printf("win32 port: FIFO and publish/subscribe passed\n");
    return 0;
}
