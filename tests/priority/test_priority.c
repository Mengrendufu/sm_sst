#include <assert.h>

#include "sst.h"

static unsigned int faultCount;

void DBC_fault_handler(char const *module, int label) {
    (void)module;
    (void)label;
    ++faultCount;
}

static void taskHandler(SST_Task * const me, SST_Evt const * const e) {
    (void)me;
    (void)e;
}

int main(void) {
    SST_Task task;
    SST_Evt const *queue[1];
    SST_Evt const ie = SST_EVT_INITIALIZER(0);
    SST_TaskPrio const priority = SST_PRIO(1U, 24U);

    SST_Task_ctor(&task, taskHandler, taskHandler);
    SST_Task_start(&task, priority, queue, 1U, &ie);

    assert(faultCount == 0U);

    // the port sees the whole composite priority...
    assert(SST_portPrio_ == priority);
    assert((uint8_t)(SST_portPrio_ >> 8U) == 24U);

    // ...while only the low byte is the SST logical priority
    assert((uint8_t)task.prio == 1U);

    return 0;
}
