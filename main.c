/*
 * =========================================================
 * Experimento: Proteção contra Race Condition e Overflow
 * Plataforma: AM243x LaunchPad + FreeRTOS (MCU+ SDK)
 * =========================================================
 */

#include <stdlib.h>
#include <stdint.h>

#include <kernel/dpl/DebugP.h>

#include "ti_drivers_config.h"
#include "ti_board_config.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* =========================================================
 * Estado global (AGORA PRIVADO AO MÓDULO)
 * ========================================================= */
static uint8_t system_state = 0;

/* Mutex para proteger o estado */
static SemaphoreHandle_t state_mutex;

/* =========================================================
 * FreeRTOS bootstrap task config
 * ========================================================= */
#define MAIN_TASK_PRI   (configMAX_PRIORITIES - 1)
#define MAIN_TASK_SIZE  (16384U / sizeof(configSTACK_DEPTH_TYPE))

StackType_t gMainTaskStack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
StaticTask_t gMainTaskObj;
TaskHandle_t gMainTask;

/* =========================================================
 * API SEGURA PARA O ESTADO DO SISTEMA
 * ========================================================= */

/* Leitura protegida do estado */
static uint8_t SystemState_Get(void)
{
    uint8_t value;

    xSemaphoreTake(state_mutex, portMAX_DELAY);
    value = system_state;
    xSemaphoreGive(state_mutex);

    return value;
}

/* Escrita protegida com saturação */
static void SystemState_Add(uint8_t value)
{
    xSemaphoreTake(state_mutex, portMAX_DELAY);

    if ((uint16_t)system_state + value > UINT8_MAX)
    {
        system_state = UINT8_MAX;   /* saturação */
    }
    else
    {
        system_state += value;
    }

    xSemaphoreGive(state_mutex);
}

/* =========================================================
 * Task A — Simula o operador (+1)
 * ========================================================= */
void OperatorTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        SystemState_Add(1);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

/* =========================================================
 * Task B — Simula lógica de controle (+10)
 * ========================================================= */
void ControlTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        SystemState_Add(10);
        vTaskDelay(pdMS_TO_TICKS(150));
    }
}

/* =========================================================
 * Task de monitoramento (Logger)
 * ========================================================= */
void LoggerTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        DebugP_log(
            "[tick=%lu] system_state=%u\r\n",
            xTaskGetTickCount(),
            SystemState_Get()
        );

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/* =========================================================
 * FreeRTOS bootstrap task
 * ========================================================= */
void freertos_main(void *args)
{
    (void)args;

    /* Criação do mutex que protege o estado */
    state_mutex = xSemaphoreCreateMutex();
    configASSERT(state_mutex != NULL);

    /* Task do operador */
    xTaskCreate(
        OperatorTask,
        "Operator",
        1024,
        NULL,
        tskIDLE_PRIORITY + 2,
        NULL
    );

    /* Task de controle */
    xTaskCreate(
        ControlTask,
        "Control",
        1024,
        NULL,
        tskIDLE_PRIORITY + 3,
        NULL
    );

    /* Task de monitoramento */
    xTaskCreate(
        LoggerTask,
        "Logger",
        1024,
        NULL,
        tskIDLE_PRIORITY + 1,
        NULL
    );

    /* Bootstrap não é mais necessária */
    vTaskDelete(NULL);
}

/* =========================================================
 * main()
 * ========================================================= */
int main(void)
{
    /* Inicialização do SoC e da placa */
    System_init();
    Board_init();

    /* Criação da task bootstrap */
    gMainTask = xTaskCreateStatic(
        freertos_main,
        "freertos_main",
        MAIN_TASK_SIZE,
        NULL,
        MAIN_TASK_PRI,
        gMainTaskStack,
        &gMainTaskObj
    );

    configASSERT(gMainTask != NULL);

    /* Inicia o escalonador */
    vTaskStartScheduler();

    /* Nunca deve chegar aqui */
    DebugP_assertNoLog(0);
    return 0;
}
