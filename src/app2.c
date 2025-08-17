#include "app2.h"
#include "FreeRTOS.h"
#include "task.h"
#include "screen.h"


//refescar display
void DisplayTask(void *param){
    board_t board = (board_t)param;
    TickType_t last_wake_time = xTaskGetTickCount();
    for(;;) {
        ScreenRefresh(board->screen);
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(1));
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

void App2Init(board_t board) {
    xTaskCreate(DisplayTask, "Display",256, (void *)board, tskIDLE_PRIORITY + 2, NULL);

    xTaskCreate(BlinkTask, "Blink", 256, (void *)board, tskIDLE_PRIORITY + 1, NULL);
}