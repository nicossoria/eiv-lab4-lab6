#include "app2.h"
#include "FreeRTOS.h"
#include "task.h"
#include "screen.h"
#include "digital.h"
#include <string.h> 

static app_state_t state = STATE_STARTUP;
static clock_time_t edit_time;
static clock_time_t edit_alarm;
static clock_t my_clock;
static bool time_set = false;
static bool alarm_set = false;
static bool alarm_triggered = false;


static void DisplayTask(void * param) {
    board_t board = (board_t)param;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        ScreenRefresh(board->screen);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(1));
    }
}

static void KeyTask(void * param) {
    board_t board = (board_t)param;
    TickType_t time_press_start = 0;
    TickType_t alarm_press_start = 0;

    for (;;) {

        if (DigitalInputGetIsActive(board->set_alarm)) {
            if (alarm_press_start == 0) {
                alarm_press_start = xTaskGetTickCount();
            } else if ((xTaskGetTickCount() - alarm_press_start) >= pdMS_TO_TICKS(3000)) {
                alarm_press_start = 0;
                if (time_set) {
                    if (alarm_set) {
                        ClockGetAlarm(my_clock, &edit_alarm);
                    } else {
                        memset(&edit_alarm, 0, sizeof(edit_alarm));
                    }
                    state = STATE_ALARM_SET_MINUTES;
                }
            }
        } else {
            alarm_press_start = 0;
        }

        if (DigitalInputGetIsActive(board->set_time)) {
            if (time_press_start == 0) {
                time_press_start = xTaskGetTickCount();
            } else if ((xTaskGetTickCount() - time_press_start) >= pdMS_TO_TICKS(3000)) {
                time_press_start = 0;
                ClockGetTime(my_clock, &edit_time);
                state = STATE_SET_MINUTES;
            }
        } else {
            time_press_start = 0;
        }

        if (state == STATE_SET_MINUTES) {
            if (DigitalWasActive(board->increment)) {
                uint8_t m = edit_time.time.minutes[0] + edit_time.time.minutes[1] * 10;
                m = (uint8_t)((m + 1) % 60);
                edit_time.time.minutes[0] = (uint8_t)(m % 10);
                edit_time.time.minutes[1] = (uint8_t)(m / 10);
            }
            if (DigitalWasActive(board->decrement)) {
                uint8_t m = edit_time.time.minutes[0] + edit_time.time.minutes[1] * 10;
                m = (m == 0) ? 59 : (uint8_t)(m - 1);
                edit_time.time.minutes[0] = (uint8_t)(m % 10);
                edit_time.time.minutes[1] = (uint8_t)(m / 10);
            }
            if (DigitalWasActive(board->accept)) {
                state = STATE_SET_HOURS;
            }
            if (DigitalWasActive(board->cancel)) {
                state = time_set ? STATE_CLOCK_RUNNING : STATE_STARTUP;
            }
        }

        if (state == STATE_SET_HOURS) {
            if (DigitalWasActive(board->increment)) {
                uint8_t h = edit_time.time.hours[0] + edit_time.time.hours[1] * 10;
                h = (uint8_t)((h + 1) % 24);
                edit_time.time.hours[0] = (uint8_t)(h % 10);
                edit_time.time.hours[1] = (uint8_t)(h / 10);
            }
            if (DigitalWasActive(board->decrement)) {
                uint8_t h = edit_time.time.hours[0] + edit_time.time.hours[1] * 10;
                h = (h == 0) ? 23 : (uint8_t)(h - 1);
                edit_time.time.hours[0] = (uint8_t)(h % 10);
                edit_time.time.hours[1] = (uint8_t)(h / 10);
            }
            if (DigitalWasActive(board->accept)) {
                ClockSetTime(my_clock, &edit_time);
                time_set = true;
                state = STATE_CLOCK_RUNNING;
            }
            if (DigitalWasActive(board->cancel)) {
                state = time_set ? STATE_CLOCK_RUNNING : STATE_STARTUP;
            }
        }

        if (state == STATE_ALARM_SET_MINUTES) {
            if (DigitalWasActive(board->increment)) {
                uint8_t m = edit_alarm.time.minutes[0] + edit_alarm.time.minutes[1] * 10;
                m = (uint8_t)((m + 1) % 60);
                edit_alarm.time.minutes[0] = (uint8_t)(m % 10);
                edit_alarm.time.minutes[1] = (uint8_t)(m / 10);
            }
            if (DigitalWasActive(board->decrement)) {
                uint8_t m = edit_alarm.time.minutes[0] + edit_alarm.time.minutes[1] * 10;
                m = (m == 0) ? 59 : (uint8_t)(m - 1);
                edit_alarm.time.minutes[0] = (uint8_t)(m % 10);
                edit_alarm.time.minutes[1] = (uint8_t)(m / 10);
            }
            if (DigitalWasActive(board->accept)) {
                state = STATE_ALARM_SET_HOURS;
            }
            if (DigitalWasActive(board->cancel)) {
                state = STATE_CLOCK_RUNNING; 
            }
        }

        if (state == STATE_ALARM_SET_HOURS) {
            if (DigitalWasActive(board->increment)) {
                uint8_t h = edit_alarm.time.hours[0] + edit_alarm.time.hours[1] * 10;
                h = (uint8_t)((h + 1) % 24);
                edit_alarm.time.hours[0] = (uint8_t)(h % 10);
                edit_alarm.time.hours[1] = (uint8_t)(h / 10);
            }
            if (DigitalWasActive(board->decrement)) {
                uint8_t h = edit_alarm.time.hours[0] + edit_alarm.time.hours[1] * 10;
                h = (h == 0) ? 23 : (uint8_t)(h - 1);
                edit_alarm.time.hours[0] = (uint8_t)(h % 10);
                edit_alarm.time.hours[1] = (uint8_t)(h / 10);
            }
            if (DigitalWasActive(board->accept)) {
                ClockSetAlarm(my_clock, &edit_alarm);
                alarm_set = true;
                state = STATE_CLOCK_RUNNING;
            }
            if (DigitalWasActive(board->cancel)) {
                state = STATE_CLOCK_RUNNING;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void StateTask(void * param) {
    board_t board = (board_t)param;
    TickType_t last = xTaskGetTickCount();
    static app_state_t last_state = (app_state_t)-1;
    clock_time_t now;

    for (;;) {
        if (state != last_state) {
            DisplayFlashDigit(board->screen, 0, 3, 0);
            DisplayFlashPoints(board->screen, 0, 3, 0);
            ScreenDisablePoint(board->screen, 0);
            ScreenDisablePoint(board->screen, 2);
            ScreenDisablePoint(board->screen, 3);

            switch (state) {
            case STATE_SET_MINUTES:
                ScreenDisableDigit(board->screen, 0);
                ScreenDisableDigit(board->screen, 1);
                ScreenEnableDigit(board->screen, 2);
                ScreenEnableDigit(board->screen, 3);
                DisplayFlashDigit(board->screen, 2, 3, 60);
                DisplayFlashPoints(board->screen, 1, 1, 60);
                break;

            case STATE_SET_HOURS:
                ScreenEnableDigit(board->screen, 0);
                ScreenEnableDigit(board->screen, 1);
                ScreenDisableDigit(board->screen, 2);
                ScreenDisableDigit(board->screen, 3);
                DisplayFlashDigit(board->screen, 0, 1, 60);
                DisplayFlashPoints(board->screen, 1, 1, 60);
                break;

            case STATE_ALARM_SET_MINUTES:
                ScreenDisableDigit(board->screen, 0);
                ScreenDisableDigit(board->screen, 1);
                ScreenEnableDigit(board->screen, 2);
                ScreenEnableDigit(board->screen, 3);
                DisplayFlashDigit(board->screen, 2, 3, 60);
                ScreenEnablePoint(board->screen, 0);
                ScreenEnablePoint(board->screen, 1);
                ScreenEnablePoint(board->screen, 2);
                ScreenEnablePoint(board->screen, 3);
                break;

            case STATE_ALARM_SET_HOURS:
                ScreenEnableDigit(board->screen, 0);
                ScreenEnableDigit(board->screen, 1);
                ScreenDisableDigit(board->screen, 2);
                ScreenDisableDigit(board->screen, 3);
                DisplayFlashDigit(board->screen, 0, 1, 60);
                ScreenEnablePoint(board->screen, 0);
                ScreenEnablePoint(board->screen, 1);
                ScreenEnablePoint(board->screen, 2);
                ScreenEnablePoint(board->screen, 3);
                break;

            case STATE_STARTUP:
                ScreenEnableDigit(board->screen, 0);
                ScreenEnableDigit(board->screen, 1);
                ScreenEnableDigit(board->screen, 2);
                ScreenEnableDigit(board->screen, 3);
                ScreenEnablePoint(board->screen, 1);
                DisplayFlashDigit(board->screen, 0, 3, 60);
                DisplayFlashPoints(board->screen, 1, 1, 60);
                break;

            case STATE_CLOCK_RUNNING:
                AlarmLedOff(board->alarm_led);
                ScreenEnableDigit(board->screen, 0);
                ScreenEnableDigit(board->screen, 1);
                ScreenEnableDigit(board->screen, 2);
                ScreenEnableDigit(board->screen, 3);
            default:
                ScreenEnablePoint(board->screen, 1);
                break;
            }

            last_state = state;
        }

        if (state == STATE_STARTUP) {
            uint8_t d[4] = {0, 0, 0, 0};
            ScreenWriteBCD(board->screen, d, 4);

        } else if (state == STATE_CLOCK_RUNNING) {
            ClockGetTime(my_clock, &now);
            uint8_t d[4] = { now.time.hours[1], now.time.hours[0], now.time.minutes[1], now.time.minutes[0] };
            ScreenWriteBCD(board->screen, d, 4);
            ScreenEnablePoint(board->screen, 1);  // separador de HH:MM

        } else if (state == STATE_SET_MINUTES) {
            uint8_t d[4] = { edit_time.time.hours[1], edit_time.time.hours[0], edit_time.time.minutes[1], edit_time.time.minutes[0] };
            ScreenWriteBCD(board->screen, d, 4);

        } else if (state == STATE_SET_HOURS) {
            uint8_t d[4] = { edit_time.time.hours[1], edit_time.time.hours[0], edit_time.time.minutes[1], edit_time.time.minutes[0] };
            ScreenWriteBCD(board->screen, d, 4);

        } else if (state == STATE_ALARM_SET_MINUTES) {
            uint8_t d[4] = { edit_alarm.time.hours[1], edit_alarm.time.hours[0], edit_alarm.time.minutes[1], edit_alarm.time.minutes[0] };
            ScreenWriteBCD(board->screen, d, 4);

        } else if (state == STATE_ALARM_SET_HOURS) {
            uint8_t d[4] = { edit_alarm.time.hours[1], edit_alarm.time.hours[0], edit_alarm.time.minutes[1], edit_alarm.time.minutes[0] };
            ScreenWriteBCD(board->screen, d, 4);
        }

        vTaskDelayUntil(&last, pdMS_TO_TICKS(50)); // refresco del "modelo" de pantalla
    }
}

static void ClockTask(void * param) {
    (void)param;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        ClockNewTick(my_clock);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(1000));
    }
}

void AlarmTask(void * param) {
    board_t board = (board_t)param;
    TickType_t last = xTaskGetTickCount();
    clock_time_t now, alarm;

    for(;;){
        if (alarm_set){
            ClockGetTime(my_clock, &now);
            ClockGetAlarm(my_clock, &alarm);
            if (now.time.hours[0] == alarm.time.hours[0] &&
                now.time.hours[1] == alarm.time.hours[1] &&
                now.time.minutes[0] == alarm.time.minutes[0] &&
                now.time.minutes[1] == alarm.time.minutes[1]) {
                if (!alarm_triggered) {
                    alarm_triggered = true;
                    AlarmLedOn(board->alarm_led);
                }
            }
        }
        if (alarm_triggered){
            if(DigitalWasActive(board->accept)) {
                uint8_t total_min = alarm.time.minutes[0] + alarm.time.minutes[1] * 10;
                total_min = (total_min + 5) % 60;
                alarm.time.minutes[0] = total_min % 10;
                alarm.time.minutes[1] = total_min / 10;

                if (total_min < (now.time.minutes[0] + now.time.minutes[1] * 10)) {
                    uint8_t h = alarm.time.hours[0] + alarm.time.hours[1] * 10;
                    h = (h + 1) % 24;
                    alarm.time.hours[0] = h % 10;
                    alarm.time.hours[1] = h / 10;
                }
                ClockSetAlarm(my_clock, &alarm);
                alarm_triggered = false;
                AlarmLedOff(board->alarm_led);
            }

            if (DigitalWasActive(board->cancel)) {
                uint8_t h = alarm.time.hours[0] + alarm.time.hours[1] * 10;
                uint8_t m = alarm.time.minutes[0] + alarm.time.minutes[1] * 10;
                ClockSetAlarm(my_clock, &alarm);
                alarm_triggered = false;
                AlarmLedOff(board->alarm_led);
            }
        }
        vTaskDelayUntil(&last, pdMS_TO_TICKS(500));
    }
}

void App2Init(board_t board) {
    my_clock = ClockCreate(5);
    clock_time_t start_time = {0};
    ClockSetTime(my_clock, &start_time);

    AlarmLedOff(board->alarm_led);

    xTaskCreate(DisplayTask, "Display", 256, (void *)board, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(KeyTask,     "Key",     512, (void *)board, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(StateTask,   "State",   512, (void *)board, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(ClockTask,   "Clock",   256, NULL,          tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(AlarmTask,   "Alarm",   256, (void *)board, tskIDLE_PRIORITY + 1, NULL);
}
