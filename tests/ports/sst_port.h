#ifndef SST_PORT_H_
#define SST_PORT_H_

#include <stdint.h>

//----------------------------------------------------------------------------
// SST configuration for the host reference port
//
// NOTE: a real port sets these for its target. The application-level
// "sst_config.h" is included right here, because the port header is the only
// channel through which the core reads the configuration -- the core never
// names "sst_config.h" itself, so one port can serve several applications.
// The values below are the defaults used by the host tests
// "sst_config.h" is distributed with the APPLICATION: the port header is the
// only channel through which the SST core reads the configuration, so every
// application ships its own file (the tests ship tests/sst_config.h)
#include "sst_config.h"

// SST build options (set to 1 to enable, keep 0 to disable)
//   USE_ISR_API       - the *FromISR APIs (post / publish / tick)
//   USE_ISR_POOL_API  - the *FromISR event pool APIs (new / gc)
// NOTE: USE_ISR_API with event pools requires USE_ISR_POOL_API=1
#ifndef USE_ISR_API
#define USE_ISR_API 0
#endif

#ifndef USE_ISR_POOL_API
#define USE_ISR_POOL_API 0
#endif

//----------------------------------------------------------------------------
// lo: SST, hi: host framework; pack as (framework << 8) | sst
typedef uint16_t SST_TaskPrio;

#define SST_PRIO(sst_, framework_) \
    ((SST_TaskPrio)(((uint16_t)(framework_) << 8U) | (uint16_t)(sst_)))

// additional SST-PORT task operations for the host
#define SST_PORT_TASK_OPER \
    void SST_Task_setPrio(SST_Task * const me, SST_TaskPrio prio);

// SST-PORT critical section: single-threaded host, nothing to guard
#define SST_PORT_CRIT_STAT
#define SST_PORT_CRIT_ENTRY() ((void)0)
#define SST_PORT_CRIT_EXIT()  ((void)0)

// SST task notification: the host tests pull the events explicitly
#define SST_TASK_NOTIFY_(me_) ((void)(me_))

// SST critical section in an ISR context (host: single-threaded, no state)
#define SST_PORT_CRIT_STAT_ISR      uint8_t critIsrSta_;
#define SST_PORT_CRIT_ENTRY_ISR()   ((void)(critIsrSta_ = 0U))
#define SST_PORT_CRIT_EXIT_ISR()    ((void)critIsrSta_)

// SST task notification from an ISR: the host tests only raise the flag
#define SST_TASK_NOTIFY_FROM_ISR_(me_, pxWoken_) \
    do { (void)(me_); *(pxWoken_) = 1U; } while (0)

// the application calls this at the end of its ISR (host: nothing to do)
#define SST_PORT_YIELD_FROM_ISR_(pxWoken_) ((void)(pxWoken_))

// SST task wait: the host tests never block
#define SST_TASK_WAIT_(me_) ((void)(me_))

// the SST scheduler lock key type
typedef uint32_t SST_LockKey;

// host-only observation hook for the tests
extern SST_TaskPrio SST_portPrio_; // last priority seen by the port

#endif // SST_PORT_H_
