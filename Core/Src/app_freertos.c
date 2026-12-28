/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : app_freertos.c
  * Description        : FreeRTOS applicative file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_freertos.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
osMessageQueueId_t CANQueueHandle;


osThreadId_t screenUpdateHandler;
const osThreadAttr_t screenTask_attributes = {
  .name = "screenTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 256 * 4
};

osThreadId_t turnToggleHandler;
const osThreadAttr_t turnToggleTask_attributes = {
  .name = "turnToggleTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 128 * 4
};

osThreadId_t pollForDTCHandler;
const osThreadAttr_t pollForDTC_attributes = {
  .name = "pollForDTCTask",
  .priority = (osPriority_t) osPriorityHigh,
  .stack_size = 256 * 4
};

osThreadId_t CANStartHandler;
const osThreadAttr_t CANStart_attributes = {
  .name = "CANStartTask",
  .priority = (osPriority_t) osPriorityRealtime,
  .stack_size = 128 * 4
};

osThreadId_t DecodeTaskHandle;
const osThreadAttr_t DecodeTask_attributes = {
    .name = "DecodeTask",
    .stack_size = 512*4,
    .priority = osPriorityAboveNormal
};
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 1024 * 4
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  CANQueueHandle = osMessageQueueNew(32, sizeof(CANMessage_t), NULL);
  /* USER CODE END RTOS_QUEUES */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);
  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  screenUpdateHandler = osThreadNew(StartScreenTask, NULL, &screenTask_attributes);
  turnToggleHandler = osThreadNew(TurnToggleTask, NULL, &turnToggleTask_attributes);
  pollForDTCHandler = osThreadNew(PollForDTC, NULL, &pollForDTC_attributes);
  DecodeTaskHandle = osThreadNew(StartDecodeTask, NULL, &DecodeTask_attributes);
  CANStartHandler = osThreadNew(CANStartTask, NULL, &CANStart_attributes);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}
/* USER CODE BEGIN Header_StartDefaultTask */
/**
* @brief Function implementing the defaultTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDefaultTask */
// void StartDefaultTask(void *argument)
// {
//   /* USER CODE BEGIN defaultTask */
// //   /* Infinite loop */
// //   for(;;)
// //   {
// //     osDelay(1);
// //   }
//   /* USER CODE END defaultTask */
// }

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

