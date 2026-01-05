// #include <stdlib.h>
// #include <stdint.h>
// #include <kernel/dpl/DebugP.h>
// #include "ti_drivers_config.h"
// #include "ti_board_config.h"
// #include "FreeRTOS.h"
// #include "task.h"

// /* =========================================================
//  * Variável global compartilhada (BUG proposital)
//  * ========================================================= */
// volatile uint8_t system_state = 0;

// /* =========================================================
//  * FreeRTOS bootstrap task config
//  * ========================================================= */
// #define MAIN_TASK_PRI  (configMAX_PRIORITIES-1)
// #define MAIN_TASK_SIZE (16384U/sizeof(configSTACK_DEPTH_TYPE))

// StackType_t gMainTaskStack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
// StaticTask_t gMainTaskObj;
// TaskHandle_t gMainTask;

// /* =========================================================
//  * Forward declarations
//  * ========================================================= */
// void uart_echo(void *args);
// void OperatorTask(void *pvParameters);

// /* =========================================================
//  * Task A — Simula o operador
//  * Incrementa system_state sem proteção
//  * ========================================================= */
// void OperatorTask(void *pvParameters)
// {
//     (void)pvParameters;

//     for (;;)
//     {
//         system_state++;              /* BUG: não atômico */
//         vTaskDelay(pdMS_TO_TICKS(200));
//     }
// }

// void LoggerTask(void *pvParameters)
// {
//     (void)pvParameters;

//     for (;;)
//     {
//         DebugP_log(
//             "[tick=%lu] system_state=%u\r\n",
//             xTaskGetTickCount(),
//             system_state
//         );

//         vTaskDelay(pdMS_TO_TICKS(500));
//     }
// }

// void ControlTask(void *pvParameters)
// {
//     (void)pvParameters;

//     for (;;)
//     {
//         system_state += 10;          /* BUG: escrita concorrente */
//         vTaskDelay(pdMS_TO_TICKS(150));
//     }
// }

// /* =========================================================
//  * FreeRTOS bootstrap task
//  * ========================================================= */
// void freertos_main(void *args)
// {
//     (void)args;

//     xTaskCreate(
//         OperatorTask,
//         "Operator",
//         1024,
//         NULL,
//         tskIDLE_PRIORITY + 2,
//         NULL
//     );

//     xTaskCreate(
//         ControlTask,
//         "Control",
//         1024,
//         NULL,
//         tskIDLE_PRIORITY + 3,   /* prioridade diferente */
//         NULL
//     );

//     xTaskCreate(
//         LoggerTask,
//         "Logger",
//         1024,
//         NULL,
//         tskIDLE_PRIORITY + 1,
//         NULL
//     );

//     vTaskDelete(NULL);
// }

// /* =========================================================
//  * main()
//  * ========================================================= */
// int main(void)
// {
//     System_init();
//     Board_init();

//     gMainTask = xTaskCreateStatic(
//         freertos_main,
//         "freertos_main",
//         MAIN_TASK_SIZE,
//         NULL,
//         MAIN_TASK_PRI,
//         gMainTaskStack,
//         &gMainTaskObj
//     );

//     configASSERT(gMainTask != NULL);

//     vTaskStartScheduler();

//     DebugP_assertNoLog(0);
//     return 0;
// }
