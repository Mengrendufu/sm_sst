#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "sst.h"

static unsigned int faultCount;

void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "[DBC] %s:%d\n", module, label);
    ++faultCount;
}

#define QLEN 4U
#define SIG_PUB 5U

static SST_Task taskA;
static SST_Task taskB;
static SST_Evt const *qA[QLEN];
static SST_Evt const *qB[QLEN];

static SST_Evt const ie = SST_EVT_INITIALIZER(0);
static SST_Evt const evt1 = SST_EVT_INITIALIZER(1);
static SST_Evt const evt2 = SST_EVT_INITIALIZER(2);
static SST_Evt const pubEvt = SST_EVT_INITIALIZER(SIG_PUB);

static volatile unsigned nA_;
static volatile unsigned nB_;
static volatile SST_Signal seqA_[QLEN];
static SST_SubscrSet subscrSto[16U];

// the application/BSP side kernel hooks (the port only ships the mechanism)
void SST_Kernel_init(void) {
}

void SST_Kernel_start(void) {
    SST_portKernelStart_(); // release the AO threads
}

void SST_Kernel_onStart(void) {
}

void SST_Kernel_onIdle(void) {
}

static void handlerInit(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

static void handlerA(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    seqA_[nA_ % QLEN] = e->sig;
    ++nA_;
}

static void handlerB(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
    ++nB_;
}

// poll a dispatch counter, because the AOs run in their own threads
static bool waitCount(volatile unsigned * const p, unsigned const want) {
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 1000000L; // 1 ms

    for (unsigned i = 0U; i < 3000U; ++i) { // ~3 s timeout
        if (*p >= want) {
            return true;
        }
        (void)nanosleep(&ts, (struct timespec *)0);
    }
    return false;
}

int main(void) {
    SST_Task_ctor(&taskA, handlerInit, handlerA);
    SST_Task_start(&taskA, (SST_TaskPrio)1U, qA, QLEN, &ie);
    SST_Task_ctor(&taskB, handlerInit, handlerB);
    SST_Task_start(&taskB, (SST_TaskPrio)2U, qB, QLEN, &ie);

    // the AO threads are parked until the port is started
    SST_Kernel_start();

    // both events posted while the AO is busy are drained in queue order
    SST_Task_post(&taskA, &evt1);
    SST_Task_post(&taskA, &evt2);
    assert(waitCount(&nA_, 2U));
    assert(seqA_[0] == 1U);
    assert(seqA_[1] == 2U);
    assert(SST_Task_getQueueUse(1U) == 0U);

    // a publish reaches every subscriber in its own thread
    SST_PubSub_init(subscrSto, 16U);
    SST_PubSub_subscribe(&taskA, SIG_PUB);
    SST_PubSub_subscribe(&taskB, SIG_PUB);

    unsigned const a0 = nA_;
    unsigned const b0 = nB_;
    SST_PubSub_publish(&pubEvt);
    assert(waitCount(&nA_, a0 + 1U));
    assert(waitCount(&nB_, b0 + 1U));

    assert(faultCount == 0U);
    printf("posix port: %u + %u events dispatched\n", nA_, nB_);
    return 0;
}
