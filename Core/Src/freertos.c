/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : FreeRTOS Application Code
  ******************************************************************************
  */
/* USER CODE END Header */



/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "cmsis_os.h"
#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

extern UART_HandleTypeDef huart1;

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */



/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* Sensor Data Structure */
typedef struct{

    float temperature;
    float humidity;

    float accel_x;
    float accel_y;
    float accel_z;

}SensorData;
/* USER CODE END PTD */



/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */



/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */



/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* Queue Handle */
osMessageQueueId_t sensorQueue;

/* Task Handles */
osThreadId_t sensorTaskHandle;
osThreadId_t uartTaskHandle;
osThreadId_t actuatorTaskHandle;

/* Software Timer */
osTimerId_t watchdogTimerHandle;

/* UART Mutex */
osMutexId_t uartMutexHandle;

/* Shared sensor data for actuator */
SensorData latestSensorData;

/* USER CODE END Variables */



/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

void MX_FREERTOS_Init(void);
void StartSensorTask(void *argument);
void StartUartTask(void *argument);
void StartActuatorTask(void *argument);
void WatchdogCallback(void *argument);

/* USER CODE END FunctionPrototypes */



/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

void MX_FREERTOS_Init(void){

  /* Create UART Mutex */
  const osMutexAttr_t uartMutex_attributes = {.name = "uartMutex" };
  uartMutexHandle = osMutexNew(&uartMutex_attributes);


  /* Create Queue */
  sensorQueue = osMessageQueueNew(5, sizeof(SensorData), NULL);


  /* Sensor Task */
  const osThreadAttr_t sensorTask_attributes = {.name = "sensorTask", .stack_size = 256 * 4, .priority = (osPriority_t) osPriorityNormal };
  sensorTaskHandle = osThreadNew(StartSensorTask, NULL, &sensorTask_attributes);


  /* UART Task */
  const osThreadAttr_t uartTask_attributes = {.name = "uartTask", .stack_size = 256 * 4, .priority = (osPriority_t) osPriorityLow };
  uartTaskHandle = osThreadNew(StartUartTask, NULL, &uartTask_attributes);


  /* Actuator Task */
  const osThreadAttr_t actuatorTask_attributes = {.name = "actuatorTask", .stack_size = 256 * 4, .priority = (osPriority_t) osPriorityBelowNormal };
  actuatorTaskHandle = osThreadNew(StartActuatorTask, NULL, &actuatorTask_attributes);


  /* Create Watchdog Timer */
  const osTimerAttr_t watchdog_attributes = {.name = "watchdogTimer" };

  watchdogTimerHandle = osTimerNew(WatchdogCallback, osTimerPeriodic, NULL, &watchdog_attributes);
  osTimerStart(watchdogTimerHandle, 5000);
}


/* SENSOR TASK */
void StartSensorTask(void *argument){

    SensorData data;

    for(;;){

        /* Simulated DHT11 values */
        data.temperature = 20 + rand() % 10;
        data.humidity = 50 + rand() % 20;

        /* Simulated MPU6050 accelerometer */
        data.accel_x = ((float)(rand() % 400) - 200) / 100.0;
        data.accel_y = ((float)(rand() % 400) - 200) / 100.0;
        data.accel_z = ((float)(rand() % 200) + 800) / 100.0;

        latestSensorData = data;

        osMessageQueuePut(sensorQueue, &data, 0, osWaitForever);

        osDelay(2000);
    }
}


/* UART TASK */
void StartUartTask(void *argument){

    SensorData data;
    char msg[150];

    for(;;){
        if(osMessageQueueGet(sensorQueue, &data, NULL, osWaitForever) == osOK){

            osMutexAcquire(uartMutexHandle, osWaitForever);

            sprintf(msg,
            "Temp: %.2f C | Humidity: %.2f %% | AccelX: %.2f | AccelY: %.2f | AccelZ: %.2f\r\n",
            data.temperature,
            data.humidity,
            data.accel_x,
            data.accel_y,
            data.accel_z);

            HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
            osMutexRelease(uartMutexHandle);
        }
    }
}


/* ACTUATOR TASK */
void StartActuatorTask(void *argument){
    for(;;){
        if(fabs(latestSensorData.accel_x) > 3 || fabs(latestSensorData.accel_y) > 3){
            HAL_GPIO_WritePin(LED_Pin_GPIO_Port, LED_Pin_Pin, GPIO_PIN_SET);

            osMutexAcquire(uartMutexHandle, osWaitForever);
            printf("Motion Detected -> LED ON\r\n");
            osMutexRelease(uartMutexHandle);
        }
        else{
            HAL_GPIO_WritePin(LED_Pin_GPIO_Port, LED_Pin_Pin, GPIO_PIN_RESET);

            osMutexAcquire(uartMutexHandle, osWaitForever);
            printf("No Motion -> LED OFF\r\n");
            osMutexRelease(uartMutexHandle);
        }

        osDelay(500);
    }
}


/* WATCHDOG TIMER */
void WatchdogCallback(void *argument){

    osMutexAcquire(uartMutexHandle, osWaitForever);
    printf("System Alive - Watchdog Timer\r\n");
    osMutexRelease(uartMutexHandle);
}

/* USER CODE END Application */
