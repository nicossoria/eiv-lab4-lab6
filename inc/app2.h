#ifndef APP2_H_
#define APP2_H_

#include "bsp.h"
#include "clock.h"
#include "screen.h"

typedef enum{
    STATE_STARTUP,
    STATE_CLOCK_RUNNING,
    STATE_SET_MINUTES,
    STATE_SET_HOURS,
    STATE_ALARM_SET_MINUTES,
    STATE_ALARM_SET_HOURS,
} app_state_t;

void App2Init(board_t board);

#endif