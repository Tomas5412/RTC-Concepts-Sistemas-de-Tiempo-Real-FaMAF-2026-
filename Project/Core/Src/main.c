/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "timers.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
const typedef struct {
  GPIO_TypeDef* port;
  uint16_t pin;
  GPIO_PinState state;
} pinInstruction_typedef;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
SemaphoreHandle_t buttonSem = NULL;
QueueHandle_t queueChallenge1 = NULL;

QueueHandle_t queueChallenge2 = NULL;

QueueSetHandle_t queueSetChallenge3 = NULL;
QueueHandle_t speedQueueChallenge3 = NULL;
QueueHandle_t directionQueueChallenge3 = NULL;

QueueHandle_t globalQueueCh4 = NULL;

SemaphoreHandle_t timeoutSem = NULL;

SemaphoreHandle_t semCh7 = NULL;
QueueSetHandle_t queueSetChallenge7 = NULL;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
void vProducerTaskChallenge1(void *pvParameters){
  QueueHandle_t queue = pvParameters;
  uint16_t counter = 0;
  BaseType_t semStatus = pdFALSE;
  while(1){
      semStatus = xSemaphoreTake(buttonSem, 0);
      if(semStatus == pdTRUE){
        counter++;
        xQueueSendToBack(queue, &counter, 0);
        // Should we do something if the queue is full?
      }
    }
}

void vConsumerTaskChallenge1(void *pvParameters){
  QueueHandle_t queue = pvParameters;
  BaseType_t queueStatus = pdFALSE;
  uint16_t counter = 0;

  while(1){
    queueStatus = xQueueReceive(queue, &counter, 0);
    if(queueStatus == pdPASS){

        HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, ((counter & 0b1) == 0) ? GPIO_PIN_RESET : GPIO_PIN_SET);
        HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, ((counter & 0b10) == 0) ? GPIO_PIN_RESET : GPIO_PIN_SET);
        HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin, ((counter & 0b100) == 0) ? GPIO_PIN_RESET : GPIO_PIN_SET);
        HAL_GPIO_WritePin(LD6_GPIO_Port, LD6_Pin, ((counter & 0b1000) == 0) ? GPIO_PIN_RESET : GPIO_PIN_SET);

    }
  }
}

void vChallenge1(){
  buttonSem = xSemaphoreCreateBinary();
	queueChallenge1 = xQueueCreate(16, sizeof( uint16_t ));
  if(queueChallenge1 != NULL){
    xTaskCreate(vProducerTaskChallenge1,"Producer",100,queueChallenge1,1,NULL);
    xTaskCreate(vConsumerTaskChallenge1, "Consumer",100,queueChallenge1,1,NULL);
  }
}


void vTaskSequentialBlinkCh2(void *pvParameters){
	TickType_t delay = pdMS_TO_TICKS(500);
	uint16_t counter = 0;
	GPIO_PinState ledState;
	const pinInstruction_typedef off_message[4] = {{GPIOD, LD6_Pin, GPIO_PIN_RESET}, {GPIOD, LD5_Pin, GPIO_PIN_RESET}, {GPIOD, LD3_Pin, GPIO_PIN_RESET}, {GPIOD, LD4_Pin, GPIO_PIN_RESET}};
	const pinInstruction_typedef on_message[4] = {{GPIOD, LD6_Pin, GPIO_PIN_SET}, {GPIOD, LD5_Pin, GPIO_PIN_SET}, {GPIOD, LD3_Pin, GPIO_PIN_SET}, {GPIOD, LD4_Pin, GPIO_PIN_SET}};
	BaseType_t status = pdFALSE;
	uint16_t leds[4] = {LD6_Pin,LD5_Pin,LD3_Pin,LD4_Pin};

		while(1){
			ledState = HAL_GPIO_ReadPin(GPIOD, leds[counter]);
			if(ledState == GPIO_PIN_SET){
				status = xQueueSendToBack(queueChallenge2, (void *) &off_message[counter], 10);
				if (status == pdTRUE) counter = (counter + 1) % 4;
			}
			else{
				status = xQueueSendToBack(queueChallenge2, (void *) &on_message[counter], 10);
			}
			vTaskDelay(delay);
		}
}

void vQueueProcessTask(void *pvParameters){
  QueueHandle_t queue = queueChallenge2;
  pinInstruction_typedef target = {GPIOD, LD6_Pin, GPIO_PIN_RESET};
  BaseType_t queueStatus = pdFALSE;
  while(1){
    queueStatus = xQueueReceive(queue, (void *) &target, 10);
    if(queueStatus == pdTRUE)
    	HAL_GPIO_WritePin(target.port, target.pin, target.state);
  }
}

void vChallenge2(){
  queueChallenge2 = xQueueCreate(16, sizeof( pinInstruction_typedef ));
  xTaskCreate(vTaskSequentialBlinkCh2, "producer", 100, NULL, 1, NULL);
  xTaskCreate(vQueueProcessTask, "handler", 100, &queueChallenge2, 1, NULL);
}


void vDirectionTaskChallenge3(void *pvParameters){
  QueueHandle_t *queue = (QueueHandle_t *) pvParameters;
  char direction = 'I';
  BaseType_t semStatus = pdFALSE;
  while(1){
      semStatus = xSemaphoreTake(buttonSem, 0);
      if(semStatus == pdTRUE){
        if(direction == 'I') direction = 'D'; else direction = 'I';
        xQueueSendToBack(*queue, &direction, 0);
    }
  }
}

void vSpeedTaskChallenge3(void *pvParameters){
  QueueHandle_t *queue = (QueueHandle_t *) pvParameters;
  uint16_t speeds[8] = {100,300,200,150,200,100,300,150};
  uint16_t counter = 0;
  TickType_t tickCount = xTaskGetTickCount();
  TickType_t delay = pdMS_TO_TICKS(5000);
  while(1){
    xQueueSendToBack(*queue, &speeds[counter],0);
    counter = (counter + 1) % 8;
    vTaskDelayUntil(&tickCount, delay);
  }
}

void vKnightRiderTask(void *pvParameters){
	TickType_t delay = pdMS_TO_TICKS(500);
	uint16_t counter = 0;
	GPIO_PinState ledState;
	uint16_t leds[4] = {LD6_Pin,LD5_Pin,LD3_Pin,LD4_Pin};
  QueueSetMemberHandle_t queueMember;
  char direction = 'I';

	  while(1){
      queueMember = xQueueSelectFromSet(queueSetChallenge3, 0);
      if (queueMember == speedQueueChallenge3){
        xQueueReceive(speedQueueChallenge3, &delay, 0);
      }
      if (queueMember == directionQueueChallenge3){
        xQueueReceive(directionQueueChallenge3, &direction, 0);
      }

	  ledState = HAL_GPIO_ReadPin(GPIOD, leds[counter]);
	  if(ledState == GPIO_PIN_SET){
			HAL_GPIO_WritePin(GPIOD,leds[counter],GPIO_PIN_RESET);
			if (direction == 'D'){
				counter = (counter == 0)? 3 : ((counter - 1) % 4);
			}
			else{
				counter = (counter + 1) % 4;
			}
	  }
	  else{
			HAL_GPIO_WritePin(GPIOD,leds[counter],GPIO_PIN_SET);
		}
	  vTaskDelay(delay);
	  }
}

void vChallenge3(){
  buttonSem = xSemaphoreCreateBinary();
  queueSetChallenge3 = xQueueCreateSet(32);

  speedQueueChallenge3 = xQueueCreate(16, sizeof( uint16_t ));
  xQueueAddToSet(speedQueueChallenge3, queueSetChallenge3);
  
  directionQueueChallenge3 = xQueueCreate(16, sizeof( char ));
  xQueueAddToSet(directionQueueChallenge3, queueSetChallenge3);
  
  xTaskCreate(vDirectionTaskChallenge3, "Direction sender", 100, &directionQueueChallenge3, 1, NULL);
  xTaskCreate(vSpeedTaskChallenge3, "Speed sender", 100, &speedQueueChallenge3, 1, NULL);
  xTaskCreate(vKnightRiderTask, "Consumer", 100, NULL, 1, NULL);
}

void vReadButtonTaskCh4(void *pvParameters){
  QueueHandle_t *queue = (QueueHandle_t *) pvParameters;
  uint16_t counter = 0;
  BaseType_t semStatus = pdFALSE;
  while(1){
      semStatus = xSemaphoreTake(buttonSem, 0);
      if(semStatus == pdTRUE){
        counter++;
        xQueueOverwrite(*queue, &counter);
      }
    }
}

void vEvenReadCh4(void *pvParameters){
	QueueHandle_t *queue = (QueueHandle_t *) pvParameters;
	uint16_t counter = 0;
	BaseType_t queueStatus = pdFALSE;
	GPIO_PinState state = GPIO_PIN_RESET;
	while(1){
		queueStatus = xQueuePeek(*queue, &counter, 10);
		if(queueStatus == pdTRUE) {
			state = (counter % 2 == 0) ? GPIO_PIN_SET : GPIO_PIN_RESET;
			HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin, state);
		}
	}
}

void vOddReadCh4(void *pvParameters){
	QueueHandle_t *queue = (QueueHandle_t *) pvParameters;
	uint16_t counter = 0;
	BaseType_t queueStatus = pdFALSE;
	GPIO_PinState state = GPIO_PIN_RESET;
	while(1){
		queueStatus = xQueuePeek(*queue, &counter,10);
		if(queueStatus == pdTRUE) {
			state = (counter % 2 != 0) ? GPIO_PIN_SET : GPIO_PIN_RESET;
			HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, state);
		}
	}
}

void vChallenge4(){
	  buttonSem = xSemaphoreCreateBinary();
	  globalQueueCh4 = xQueueCreate(1, sizeof( uint16_t ));
	  if(globalQueueCh4 != NULL){
	    xTaskCreate(vReadButtonTaskCh4,"Producer",100,&globalQueueCh4,1,NULL);
	    xTaskCreate(vEvenReadCh4,"ConsumerEven",100,&globalQueueCh4,1,NULL);
	    xTaskCreate(vOddReadCh4,"ConsumerOdd",100,&globalQueueCh4,1,NULL);
	  }
}

void vTimerCallbackCh5(TimerHandle_t xTimer){
	HAL_GPIO_WritePin(LD6_GPIO_Port, LD6_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin, GPIO_PIN_RESET);
	xSemaphoreGiveFromISR(timeoutSem,NULL);
}

void vTimeoutTaskCh5(void *pvParameters){
	TickType_t delay = pdMS_TO_TICKS(1000);
	BaseType_t semStatus = pdFALSE;
	while(1){
		semStatus = xSemaphoreTake(timeoutSem,0);
		if(semStatus == pdTRUE){
			vTaskDelay(delay);
			HAL_GPIO_WritePin(LD6_GPIO_Port, LD6_Pin, GPIO_PIN_RESET);
		}
	}
}

void vTimerControlCh5(void *pvParameters){
	TickType_t delay = pdMS_TO_TICKS(5000);
	TimerHandle_t tHandle;
	BaseType_t semStatus = xSemaphoreTake(buttonSem,10);

	while(semStatus != pdTRUE) semStatus = xSemaphoreTake(buttonSem,10);

	// From this point onwards, the button was pressed at least once.

	tHandle = xTimerCreate("ledTimer",delay,pdFALSE,0,vTimerCallbackCh5);
	HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin, GPIO_PIN_SET);

	while(1){
		semStatus = xSemaphoreTake(buttonSem,10);
		if(semStatus == pdTRUE){
			xTimerReset(tHandle, 10);
			HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin, GPIO_PIN_SET);
		}
	}
}

void vBlinkTaskCh5(void *pvParameters){
	while(1){
		HAL_GPIO_TogglePin(GPIOD, LD4_Pin);
		HAL_Delay(250);
	}
};

void vChallenge5(){
	buttonSem = xSemaphoreCreateBinary();
	timeoutSem = xSemaphoreCreateBinary();
    xTaskCreate(vBlinkTaskCh5,"Blinky",100,NULL,1,NULL);
    xTaskCreate(vTimerControlCh5,"Timer Control",100,NULL,1,NULL);
    xTaskCreate(vTimeoutTaskCh5,"Timeout",100,NULL,1,NULL);
}

void vTimerCallbackCh6(){
	HAL_GPIO_TogglePin(LD4_GPIO_Port, LD4_Pin);
}

void vTimerControllerCh6(void *pvParameters){
	uint16_t times[4] = {1000, 500, 250, 125};
	TimerHandle_t tHandle = xTimerCreate("ledTimer", times[0], pdTRUE, 0, vTimerCallbackCh6);
	uint16_t counter = 0;
	BaseType_t status = pdFALSE;
	while(1){
		status = xSemaphoreTake(buttonSem,10);
		if(status == pdTRUE){
			counter = (counter + 1) % 4;
			xTimerReset(tHandle, pdMS_TO_TICKS(times[counter]));
		}
	}
}

void vChallenge6(){
	buttonSem = xSemaphoreCreateBinary();
	xTaskCreate(vTimerControllerCh6, "Timer controller", 100, NULL, 1, NULL);
}


void vBlinkyCallbackCh7(){
	HAL_GPIO_TogglePin(LD4_GPIO_Port, LD4_Pin);
}

void vCompletedCallbackCh7(){
	xSemaphoreGiveFromISR(semCh7, NULL);
}

void vTimerControllerCh7(){
	BaseType_t loadingStatus = pdFALSE;
	QueueSetMemberHandle_t queueMember;
	TimerHandle_t blinkyTimerH = xTimerCreate("Blinky",pdMS_TO_TICKS(600),pdTRUE,0,vBlinkyCallbackCh7);
	TimerHandle_t completedTimerH = xTimerCreate("Completed", pdMS_TO_TICKS(10000),pdFALSE,0,vCompletedCallbackCh7);
	while(1){
		queueMember = xQueueSelectFromSet(queueSetChallenge7, 0);
    	if (queueMember == buttonSem){
    		if(loadingStatus == pdFALSE){
    			xTimerStart(blinkyTimerH,0);
    			xTimerStart(blinkyTimerH,0);
    			loadingStatus = pdTRUE;
    		}
    		else{
    		    HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_RESET);
    			HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin, GPIO_PIN_RESET);
    			xTimerStop(blinkyTimerH,0);
    			xTimerStop(completedTimerH,0);
    			loadingStatus = pdFALSE;
    		}
    	}
    	if (queueMember == semCh7){
    		HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_RESET);
    		HAL_GPIO_WritePin(LD5_GPIO_Port, LD5_Pin, GPIO_PIN_SET);
    		xTimerStop(blinkyTimerH,0);
    		loadingStatus = pdTRUE;
    	}
	}

}

void vChallenge7(){
	queueSetChallenge7 = xQueueCreateSet(4);
	buttonSem = xSemaphoreCreateBinary();
	semCh7 = xSemaphoreCreateBinary();
	xQueueAddToSet(buttonSem, queueSetChallenge7);
	xQueueAddToSet(semCh7, queueSetChallenge7);

	xTaskCreate(vTimerControllerCh7, "Timer controller", 100, NULL, 1, NULL);

}


/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
osThreadId defaultTaskHandle;
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
void StartDefaultTask(void const * argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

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
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  vChallenge2();
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(OTG_FS_PowerSwitchOn_GPIO_Port, OTG_FS_PowerSwitchOn_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
                          |Audio_RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : PE2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : CS_I2C_SPI_Pin */
  GPIO_InitStruct.Pin = CS_I2C_SPI_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CS_I2C_SPI_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PE4 PE5 MEMS_INT2_Pin */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|MEMS_INT2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_PowerSwitchOn_Pin */
  GPIO_InitStruct.Pin = OTG_FS_PowerSwitchOn_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(OTG_FS_PowerSwitchOn_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PDM_OUT_Pin */
  GPIO_InitStruct.Pin = PDM_OUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
  HAL_GPIO_Init(PDM_OUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : I2S3_WS_Pin */
  GPIO_InitStruct.Pin = I2S3_WS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF6_SPI3;
  HAL_GPIO_Init(I2S3_WS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SPI1_SCK_Pin SPI1_MISO_Pin SPI1_MOSI_Pin */
  GPIO_InitStruct.Pin = SPI1_SCK_Pin|SPI1_MISO_Pin|SPI1_MOSI_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : CLK_IN_Pin PB12 */
  GPIO_InitStruct.Pin = CLK_IN_Pin|GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : LD4_Pin LD3_Pin LD5_Pin LD6_Pin
                           Audio_RST_Pin */
  GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin
                          |Audio_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pins : I2S3_MCK_Pin I2S3_SCK_Pin I2S3_SD_Pin */
  GPIO_InitStruct.Pin = I2S3_MCK_Pin|I2S3_SCK_Pin|I2S3_SD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF6_SPI3;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : VBUS_FS_Pin */
  GPIO_InitStruct.Pin = VBUS_FS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(VBUS_FS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : OTG_FS_ID_Pin OTG_FS_DM_Pin OTG_FS_DP_Pin */
  GPIO_InitStruct.Pin = OTG_FS_ID_Pin|OTG_FS_DM_Pin|OTG_FS_DP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF10_OTG_FS;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : OTG_FS_OverCurrent_Pin */
  GPIO_InitStruct.Pin = OTG_FS_OverCurrent_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(OTG_FS_OverCurrent_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : Audio_SCL_Pin Audio_SDA_Pin */
  GPIO_InitStruct.Pin = Audio_SCL_Pin|Audio_SDA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	xSemaphoreGiveFromISR(buttonSem,NULL);
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END 5 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM3 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM3)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
