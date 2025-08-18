#include "app2.h"
#include "FreeRTOS.h"
#include "task.h"
#include "screen.h"
#include "digital.h"

static app_state_t state = STATE_STARTUP;
static clock_time_t edit_time;
static clock_t my_clock;
static bool time_set = false;

// refescar display
void DisplayTask(void * param) {
    board_t board = (board_t)param;
    TickType_t last_wake_time = xTaskGetTickCount();
    for (;;) {
        ScreenRefresh(board->screen);
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(1));
    }
}

void KeyTask(void * param) {
    board_t board = (board_t)param;
    TickType_t press_start = 0;

    for (;;) {
        if (DigitalInputGetIsActive(board->set_time)) {
            if (press_start == 0) {
                press_start = xTaskGetTickCount();
            } else if ((xTaskGetTickCount() - press_start) >= pdMS_TO_TICKS(3000)) {
                ClockGetTime(my_clock, &edit_time);
                state = STATE_SET_MINUTES;
            }
        } else {
            press_start = 0;
        }
        if (state == STATE_SET_MINUTES) {
            if (DigitalWasActive(board->increment)) {
                uint8_t m = edit_time.time.minutes[0] + edit_time.time.minutes[1] * 10;
                m = (m + 1) % 60;
                edit_time.time.minutes[0] = m % 10;
                edit_time.time.minutes[1] = m / 10;
            }

            if (DigitalWasActive(board->decrement)) {
                uint8_t m = edit_time.time.minutes[0] + edit_time.time.minutes[1] * 10;
                m = (m == 0) ? 59 : (m - 1);
                edit_time.time.minutes[0] = m % 10;
                edit_time.time.minutes[1] = m / 10;
            }
            if (DigitalWasActive(board->accept)) {
                state = STATE_SET_HOURS;
            }

            if (DigitalWasActive(board->cancel)) {
                if (!time_set) {
                state = STATE_STARTUP;
                } else {
                    state = STATE_CLOCK_RUNNING;
                }
            }
        }
        if (state == STATE_SET_HOURS) {
            if (DigitalWasActive(board->increment)) {
                uint8_t h = edit_time.time.hours[0] + edit_time.time.hours[1] * 10;
                h = (h + 1) % 24;
                edit_time.time.hours[0] = h % 10;
                edit_time.time.hours[1] = h / 10;
            }
            if (DigitalWasActive(board->decrement)) {
                uint8_t h = edit_time.time.hours[0] + edit_time.time.hours[1] * 10;
                h = (h == 0) ? 23 : (h - 1);
                edit_time.time.hours[0] = h % 10;
                edit_time.time.hours[1] = h / 10;
            }
            if (DigitalWasActive(board->accept)) {
                ClockSetTime(my_clock, &edit_time);
                state = STATE_CLOCK_RUNNING;
                time_set = true;
            }
            if (DigitalWasActive(board->cancel)) {
                if (!time_set) {
                    state = STATE_STARTUP;
                } else {
                    state = STATE_CLOCK_RUNNING;
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void BlinkTask(void * param) {
    board_t board = (board_t)param;
    static uint8_t zeros[4] = {0, 0, 0, 0};

    ScreenWriteBCD(board->screen, zeros, 4);
    ScreenEnablePoint(board->screen, 1);
    ScreenDisablePoint(board->screen, 0);
    ScreenDisablePoint(board->screen, 2);
    ScreenDisablePoint(board->screen, 3);

    DisplayFlashDigit(board->screen, 0, 3, 60);  // Parpadeo en los dígitos 0 y 1
    DisplayFlashPoints(board->screen, 1, 1, 60); // Parpadeo en el punto decimal

    vTaskDelete(NULL); // Eliminar la tarea después de configurar el parpadeo
}

void StateTask(void * param) {
    board_t board = (board_t)param;
    TickType_t last_wake_time = xTaskGetTickCount();
    static app_state_t last_state = -1; // detectar cambios
    clock_time_t now;

    for (;;) {
        if (state != last_state) {
            // limpiar parpadeos siempre que cambie de estado
            DisplayFlashDigit(board->screen, 0, 3, 0);
            DisplayFlashPoints(board->screen, 0, 3, 0);
            ScreenDisablePoint(board->screen, 0);
            ScreenDisablePoint(board->screen, 2);
            ScreenDisablePoint(board->screen, 3);

            if (state == STATE_CLOCK_RUNNING) {
                uint8_t digits[4] = {
                    now.time.minutes[1],
                    now.time.minutes[0],
                    now.time.hours[1],
                    now.time.hours[0],
                };
                ScreenEnableDigit(board->screen, 0);
                ScreenEnableDigit(board->screen, 1);
                ScreenEnableDigit(board->screen, 2);
                ScreenEnableDigit(board->screen, 3);
                ScreenWriteBCD(board->screen, digits, 4);
                ScreenEnablePoint(board->screen, 1);
            } else if (state == STATE_SET_MINUTES) {
                uint8_t digits[4] = {
                    edit_time.time.minutes[0],
                    edit_time.time.minutes[1],
                    edit_time.time.hours[1],
                    edit_time.time.hours[0]
                };

                ScreenDisableDigit(board->screen, 0);
                ScreenDisableDigit(board->screen, 1);
                ScreenEnableDigit(board->screen, 2);
                ScreenEnableDigit(board->screen, 3);
                
                DisplayFlashDigit(board->screen, 2, 3, 60);
                DisplayFlashPoints(board->screen, 1, 1, 60);
            } else if (state == STATE_SET_HOURS) {
                uint8_t digits[4] = {
                    edit_time.time.hours[0],
                    edit_time.time.hours[1],
                    edit_time.time.minutes[1],
                    edit_time.time.minutes[0]
                    
                    
                };
                ScreenEnableDigit(board->screen, 0);
                ScreenEnableDigit(board->screen, 1);
                ScreenDisableDigit(board->screen, 2);
                ScreenDisableDigit(board->screen, 3);
                DisplayFlashDigit(board->screen, 0, 1, 60);
                DisplayFlashPoints(board->screen, 1, 1, 60);
            } else if (state == STATE_STARTUP) {
                DisplayFlashDigit(board->screen, 0, 3, 60);
                DisplayFlashPoints(board->screen, 1, 1, 60);
            }
            last_state = state;
        }

        if (state == STATE_STARTUP) {
            uint8_t digits[4] = {0, 0, 0, 0};
            ScreenWriteBCD(board->screen, digits, 4);
        } else if (state == STATE_CLOCK_RUNNING) {
            ClockGetTime(my_clock, &now);
            uint8_t digits[4] = {now.time.hours[1], now.time.hours[0], now.time.minutes[1], now.time.minutes[0]};
            ScreenWriteBCD(board->screen, digits, 4);
            ScreenEnablePoint(board->screen, 1);
        } else if (state == STATE_SET_MINUTES) {
            uint8_t digits[4] = {0, 0, edit_time.time.minutes[1], edit_time.time.minutes[0]};
            ScreenWriteBCD(board->screen, digits, 4);
        } else if (state == STATE_SET_HOURS) {
            uint8_t digits[4] = {edit_time.time.hours[1], edit_time.time.hours[0], 0, 0};
            ScreenWriteBCD(board->screen, digits, 4);
        }

        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(200));
    }
}

void ClockTask(void * param) {
    (void)param;
    TickType_t last_wake_time = xTaskGetTickCount();
    for (;;) {
        ClockNewTick(my_clock);
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(1000));
    }
}

void App2Init(board_t board) {
    my_clock = ClockCreate(5);
    clock_time_t start_time = {0};
    ClockSetTime(my_clock, &start_time);

    xTaskCreate(DisplayTask, "Display", 256, (void *)board, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(KeyTask, "Key", 256, (void *)board, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(StateTask, "State", 256, (void *)board, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(ClockTask, "Clock", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
}