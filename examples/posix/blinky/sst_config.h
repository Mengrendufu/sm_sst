// the blinky example's SST configuration (APPLICATION LAYER)
//
// This file is part of the application (not of the SST core): the port header
// includes "sst_config.h", so the application ships it on the include path.
// The example needs a single task and static events, so pools stay disabled.

#ifndef SST_MAX_TASK
#define SST_MAX_TASK 4U
#endif

#ifndef SST_EVT_POOL_NUM
#define SST_EVT_POOL_NUM 0U
#endif

#ifndef SST_MPOOL_CTR_SIZE
#define SST_MPOOL_CTR_SIZE 2U
#endif

#ifndef SST_EQUEUE_CTR_SIZE
#define SST_EQUEUE_CTR_SIZE 1U
#endif

#ifndef SST_TIMEEVT_CTR_SIZE
#define SST_TIMEEVT_CTR_SIZE 2U
#endif
