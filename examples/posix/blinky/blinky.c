// the blinky active object

#include "sst.h"
#include "bsp.h"
#include "blinky.h"

enum {
    SIG_TICK = 1U // posted by the time event
};

#define BLINKY_PERIOD 5U // 5 ticks of 100 ms = 500 ms

static SST_Task l_blinky;
static SST_Evt const *l_blinkyQueue[8U];
static SST_Evt const l_initialEvt = SST_EVT_INITIALIZER(0);
static SST_TimeEvt l_blinkyTimeEvt;

static void Blinky_init(SST_Task * const me, SST_Evt const * const e) {
    (void)e;

    // the top-most initial transition: arm the periodic time event
    SST_TimeEvt_ctor(&l_blinkyTimeEvt, SIG_TICK, me);
    SST_TimeEvt_arm(&l_blinkyTimeEvt, BLINKY_PERIOD, BLINKY_PERIOD);
}

static void Blinky_dispatch(SST_Task * const me, SST_Evt const * const e) {
    (void)me;

    switch (e->sig) {
        case SIG_TICK: {
            BSP_ledToggle();
            break;
        }
        default: {
            break;
        }
    }
}

void Blinky_start(void) {
    SST_Task_ctor(&l_blinky, Blinky_init, Blinky_dispatch);
    SST_Task_start(&l_blinky, (SST_TaskPrio)1U, l_blinkyQueue,
                   (uint16_t)(sizeof(l_blinkyQueue) / sizeof(l_blinkyQueue[0])),
                   &l_initialEvt);
}
