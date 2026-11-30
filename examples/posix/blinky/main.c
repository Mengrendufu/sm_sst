//============================================================================
#include "sst.h"
#include "bsp.h"
#include "blinky.h"

//============================================================================
int main(void) {
    BSP_init();

    SST_Kernel_init();

    Blinky_ctor();
    Blinky_start();

    (void)SST_Kernel_run();

    return 0;
}
