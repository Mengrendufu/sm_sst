// SST configuration -- the test application's configuration
//
// NOTE: this file does not belong to the SST core. The SST kernel reads no
// configuration of its own: the port header includes "sst_config.h", so every
// application ships its own file and puts it on the include path. This is the
// configuration of the test application.
//
// A value may also be overridden from the build (-D); the #ifndef guards
// below leave that path open.

// the # of SST task priorities (1-based priorities in range 1..32)
#ifndef SST_MAX_TASK
#define SST_MAX_TASK 8U
#endif

// the # of event pools (0U disables the dynamic events entirely)
#ifndef SST_EVT_POOL_NUM
#define SST_EVT_POOL_NUM 0U
#endif

// the # of blocks in a pool must fit the SST_MPoolCtr dynamic range
#ifndef SST_MPOOL_CTR_SIZE
#define SST_MPOOL_CTR_SIZE 2U
#endif

// the # of queue entries must fit the SST_QCtr dynamic range
#ifndef SST_EQUEUE_CTR_SIZE
#define SST_EQUEUE_CTR_SIZE 1U
#endif

// the dynamic range of the time event tick counter
#ifndef SST_TIMEEVT_CTR_SIZE
#define SST_TIMEEVT_CTR_SIZE 2U
#endif
