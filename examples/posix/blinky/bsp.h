#ifndef BSP_H_
#define BSP_H_

// the board support for the blinky example: a simulated LED and the time base
// that drives SST_TimeEvt_tick()

void BSP_ledToggle(void);

// start the periodic thread that calls SST_TimeEvt_tick() every periodMs
void BSP_tickStart(unsigned const periodMs);

#endif // BSP_H_
