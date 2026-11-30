#ifndef SST_PORT_H_
#define SST_PORT_H_

// a mock port that records what the core asks the port to do. It cannot block
// (the test is single-threaded), so:
//   - SST_TASK_NOTIFY_ counts the wake-ups the core produces
//   - the test consumes a pending wake-up explicitly (mockWake_()) exactly
//     where a real AO thread would have woken up
//   - SST_TASK_WAIT_ verifies that the core only asks to wait on a queue that
//     it made non-empty first; a wait without that is counted as a violation

#include <stdbool.h>
#include <stdint.h>

#include "sst_config.h" // application-provided configuration

#define USE_ISR_API 0
#define USE_ISR_POOL_API 0

typedef uint8_t SST_TaskPrio;
typedef uint32_t SST_LockKey;

// the port-side per-task state: pending wake-ups
#define SST_PORT_TASK_ATTR  \
    unsigned sigCount; /* pending wake-ups */

#define SST_PORT_TASK_OPER  \
    void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio);

#define SST_PORT_CRIT_STAT
#define SST_PORT_CRIT_ENTRY() ((void)0)
#define SST_PORT_CRIT_EXIT()  ((void)0)

// the wake-up the core asks for: one per empty -> non-empty transition of the
// task queue (never one per posted event)
#define SST_TASK_NOTIFY_(me_) (++(me_)->sigCount)

// waits that the core asked for while the queue was empty (i.e. that a real
// port would have blocked on forever without a wake-up)
extern unsigned mockWaitWithoutSignal_;

#define SST_TASK_WAIT_(me_)                                     \
    do {                                                        \
        if (SST_EQueue_isEmpty(&(me_)->eQueue)) {               \
            ++mockWaitWithoutSignal_;                           \
        }                                                       \
    } while (0)

// consume one pending wake-up as the (previously blocked) AO thread would;
// returns 1 when a wake-up was pending, 0 otherwise
struct SST_Task; // sst_port.h is included before the SST_Task typedef
unsigned mockWake_(struct SST_Task * const me);

#endif // SST_PORT_H_
