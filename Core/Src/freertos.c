/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include <string.h>

#include "FreeRTOS.h"
#include "bsp_ins.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "usart.h"
#include "bsp_can.h"
#include "bsp_imu.h"
#include "bsp_motor.h"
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

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for uart_1 */
osThreadId_t uart_1Handle;
const osThreadAttr_t uart_1_attributes = {
  .name = "uart_1",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for uart_2 */
osThreadId_t uart_2Handle;
const osThreadAttr_t uart_2_attributes = {
  .name = "uart_2",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
static void ins_timestamp_init(void);
static uint64_t ins_timestamp_us(void);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void uart_1task(void *argument);
void uart_2task(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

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
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of uart_1 */
  uart_1Handle = osThreadNew(uart_1task, NULL, &uart_1_attributes);

  /* creation of uart_2 */
  uart_2Handle = osThreadNew(uart_2task, NULL, &uart_2_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_uart_1task */
/**
* @brief Function implementing the uart_1 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_uart_1task */
void uart_1task(void *argument)
{
  // Motor m1;
//   BSP_CAN_Init();
//   Motor_Init(&m1,0x1,0x0,-90,90,-30,30,-10,10,0,150,0,10);
//   Motor_Enable(&m1);



  /* USER CODE BEGIN uart_1task */
  /* Infinite loop */
  for(;;)
  {

    //   Motor_SetMITTarget(&m1,0,2,10,0,0.4);
    // HAL_Delay(1);
    osDelay(1000);
  }
  /* USER CODE END uart_1task */
}

/* USER CODE BEGIN Header_uart_2task */
/**
* @brief Function implementing the uart_2 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_uart_2task */
void uart_2task(void *argument)
{
  if (bsp_imu_init() != 0)
  {
    for (;;)
    {
      osDelay(100);
    }
  }

  ins_timestamp_init();

  bsp_imu_update();
  ins_init(bsp_imu_get_data());
  ins_reset_yaw();

  TickType_t last_wake = xTaskGetTickCount();

  /* USER CODE BEGIN uart_2task */
  /* Infinite loop */
  for(;;)
  {
    bsp_imu_update();
    ins_update(bsp_imu_get_data(), ins_timestamp_us());

    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1));
  }
  /* USER CODE END uart_2task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
static void ins_timestamp_init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->LAR = 0xC5ACCE55;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static uint64_t ins_timestamp_us(void)
{
  static uint32_t last_cycles = 0;
  static uint64_t total_cycles = 0;
  uint32_t now_cycles = DWT->CYCCNT;

  total_cycles += (uint32_t)(now_cycles - last_cycles);
  last_cycles = now_cycles;

  return total_cycles / (uint32_t)(SystemCoreClock / 1000000);
}
/* USER CODE END Application */

