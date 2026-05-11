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
#include "iwdg.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "flash.h"
#include "OTA.h"
#include "system_functions.h"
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

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

uint16_t update_state;
uint8_t update_counter;
uint32_t crc_calculated=0;
uint32_t start_address;
uint32_t frm_size;
HAL_StatusTypeDef status;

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
  //MX_IWDG_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  update_counter=0;
  update_state=get_frm_updaiting_state();
  HAL_IWDG_Refresh(&hiwdg);
  d("\r\nMP bootloader\r\n");
  d("\r\nCurrent state:0x%X",update_state);

  // normal start
  if ((update_state==0)||(update_state&(1<<UPDFRM_STATE_NORMAL_START))) jump_to_application();

  frm_update_settings_t *btldr_header=(frm_update_settings_t *)BOOTLOADER_STATE_ADDRESS;

  start_address=btldr_header->start_address;
  frm_size=btldr_header->size;
  crc_calculated=crc32b((unsigned char *)(APPLICATION_COPY_ADDRESS + sizeof (frm_update_settings_t)), 0, frm_size);



  if (frm_size>APPLICATION_COPY_MAX_SIZE)
  {
	  d("Error: new firmware is too big");
	  jump_to_application();
  }

  if (crc_calculated!=btldr_header->crc)
  {
	  d("\r\nBad crc! Calculated:0x%x Received:0x%x",crc_calculated,btldr_header->crc);
	  // have to change state to normal start
	  // ????????????????????????????????????????????????????????????
	  jump_to_application();
  }

  // have to clear flash
  if ((update_state&(1<<UPDFRM_STATE_START_FLASH_CLEAR))&&(!(update_state&(1<<UPDFRM_STATE_START_COPY))))
  {
	  update_state = (update_state|(1<<UPDFRM_STATE_START_FLASH_CLEAR));
	  set_frm_updaiting_state(update_state);
	  update_counter = get_frm_state_counter(UPDFRM_STATE_START_FLASH_CLEAR);
	  if (update_counter >=3 )
	  {
		  // max number of failure are reached
		  //?????????????????????????????????????????????????????
		  // have to do something
		  d("Error flash erase last 3 times");
		  __disable_irq();
		  HAL_NVIC_SystemReset();
	  }

	  add_frm_state_counter(UPDFRM_STATE_START_FLASH_CLEAR);

	  d("Start flash erasing");
	  HAL_IWDG_Refresh(&hiwdg);

	  status=flashErase(start_address, frm_size);

	  if (! flashIsEmpty(start_address, frm_size))
	  {
		  // error at erasing
		  d("Error at erasing");
		  __disable_irq();
		  HAL_NVIC_SystemReset();
	  }
	  // flash erase complete successfully
	  update_state = (update_state|(1<<UPDFRM_STATE_START_COPY));
	  set_frm_updaiting_state(update_state);
  }

  // have to copy new firmware
  d("Start coping");
  if ((update_state&(1<<UPDFRM_STATE_START_COPY))&&(!(update_state&(1<<UPDFRM_STATE_NORMAL_START))))
  {
	  update_counter = get_frm_state_counter(UPDFRM_STATE_START_COPY);
	  if (update_counter >=3 )
	  {
		  // max number of failure are reached
		  //?????????????????????????????????????????????????????
		  // have to do something
		  d("Error coping last 3 times");
		  __disable_irq();
		  HAL_NVIC_SystemReset();
	  }
	  add_frm_state_counter(UPDFRM_STATE_START_COPY);

	  status = flashWrite(start_address, (uint8_t *)(APPLICATION_COPY_ADDRESS + sizeof (frm_update_settings_t)),frm_size);
	  if (status != HAL_OK)
	  {
		  // error at coping
		  d("Error at coping");
		  __disable_irq();
		  HAL_NVIC_SystemReset();
	  }
	  // flash erase complete successfully
	  update_state = (update_state|(1<<UPDFRM_STATE_NORMAL_START));
	  set_frm_updaiting_state(update_state);
  }

  d("Update complete");

  jump_to_application();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 10;
  RCC_OscInitStruct.PLL.PLLN = 150;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 5;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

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
