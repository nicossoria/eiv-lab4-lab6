#include "app2.h"
#include "FreeRTOS.h"
#include "task.h"
#include "screen.h"
#include "digital.h"

static app_state_t state = STATE_CLOCK_RUNNING;
static clock_time_t edit_time;
static clock_t my_clock;

//refescar display
void DisplayTask(void *param){
    board_t board = (board_t)param;
    TickType_t last_wake_time = xTaskGetTickCount();
    for(;;) {
        ScreenRefresh(board->screen);
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(1));
    }
}

void KeyTask(void *param) {
    board_t board = (board_t)param;
    TickType_t press_start = 0;

    for(;;) {
        if (DigitalInputGetIsActive(board->set_time)) {
            if (press_start == 0) {
                press_start = xTaskGetTickCount();
            }else if ((xTaskGetTickCount() - press_start) >= pdMS_TO_TICKS(3000)) {
                ClockGetTime(my_clock, &edit_time);
                state = STATE_SET_MINUTES;
            }
        }else {
            press_start = 0;
        }
        if(state == STATE_SET_MINUTES) {
            if (DigitalWasActive(board->increment)) {
                uint8_t m = edit_time.time.minutes[0] + edit_time.time.minutes[1] * 10;
                m = (m + 1) % 60;
                edit_time.time.minutes[0] = m % 10;
                edit_time.time.minutes[1] = m / 10;
            }

            if(DigitalWasActive(board->decrement)) {
                uint8_t m = edit_time.time.minutes[0] + edit_time.time.minutes[1] * 10;
                m = (m==0) ? 59 : (m - 1);
                edit_time.time.minutes[0] = m % 10;
                edit_time.time.minutes[1] = m / 10;
            }
            if (DigitalWasActive(board->accept)) {
                ClockSetTime(my_clock, &edit_time);
                state = STATE_CLOCK_RUNNING;
            }
            if (DigitalWasActive(board->cancel)) {
                state = STATE_CLOCK_RUNNING;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}


void BlinkTask(void *param) {
    board_t board = (board_t)param;
    static uint8_t zeros[4] = {0, 0, 0, 0};

    ScreenWriteBCD(board->screen, zeros, 4);
    ScreenEnablePoint(board->screen, 1);
    ScreenDisablePoint(board->screen, 0);
    ScreenDisablePoint(board->screen, 2);
    ScreenDisablePoint(board->screen, 3);

    DisplayFlashDigit(board->screen, 0, 3, 60); // Parpadeo en los dígitos 0 y 1
    DisplayFlashPoints(board->screen, 1, 1, 60); // Parpadeo en el punto decimal

    vTaskDelete(NULL); // Eliminar la tarea después de configurar el parpadeo
}

void StateTask(void *param) {
    board_t board = (board_t)param;
    TickType_t last_wake_time = xTaskGetTickCount();

    for(;;) {
        if (state == STATE_CLOCK_RUNNING) {
            clock_time_t now;
            ClockGetTime(my_clock, &now);
            uint8_t digits[4] = {
                now.time.hours[0],
                now.time.hours[1],
                now.time.minutes[1],
                now.time.minutes[0]
            };
            ScreenWriteBCD(board->screen, digits, 4);
            ScreenDisablePoint(board->screen, 1);
            ScreenDisablePoint(board->screen, 0);
            ScreenDisablePoint(board->screen, 2);
            ScreenDisablePoint(board->screen, 3);
        }
        else if (state == STATE_SET_MINUTES) {
            uint8_t digits[4] = {
                edit_time.time.hours[0],
                edit_time.time.hours[1],
                edit_time.time.minutes[1],
                edit_time.time.minutes[0]
            };
            ScreenWriteBCD(board->screen, digits, 4);

            DisplayFlashDigit(board->screen, 0, 1, 80); // Parpadeo en los dígitos 0 y 1
            DisplayFlashPoints(board->screen, 1, 1, 80); // Parpadeo en el punto decimal
            ScreenEnablePoint(board->screen, 1);
            ScreenDisablePoint(board->screen, 0);
            ScreenDisablePoint(board->screen, 2);
            ScreenDisablePoint(board->screen, 3);
        }
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(200));
    }
}


void App2Init(board_t board) {
    my_clock = ClockCreate(5);
    clock_time_t start_time = {0};
    ClockSetTime(my_clock, &start_time);

    xTaskCreate(DisplayTask, "Display",256, (void *)board, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(BlinkTask, "Blink", 256, (void *)board, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(KeyTask, "Key", 256, (void *)board, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(StateTask, "State", 256, (void *)board, tskIDLE_PRIORITY + 1, NULL);

}