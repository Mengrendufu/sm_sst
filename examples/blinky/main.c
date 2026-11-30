// the blinky example: a minimal SST application on top of the POSIX port

#include "sst.h"
#include "blinky.h"

int main(void) {
    SST_Kernel_init(); // port: platform init (BSP calls it once)
    Blinky_start();    // construct and start the active object(s)
    (void)SST_Kernel_run(); // start, onStart, then the idle loop: no return
    return 0;
}
