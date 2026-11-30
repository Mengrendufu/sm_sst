#ifndef BSP_STUB_H_
#define BSP_STUB_H_

// the application/BSP side of the SST kernel hooks (see include/sst_kernel.h)
extern void (*SST_bspOnIdleFn_)(void); // optional idle hook for the tests

#endif // BSP_STUB_H_
