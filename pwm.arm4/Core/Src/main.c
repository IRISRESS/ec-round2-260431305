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
#include "i2c.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_tim.h"
#include "tim.h"
#include "usart.h"
#include "usb_device.h"
#include "gpio.h"
#include "bsp_uart.h"
#include<stdio.h>
#include"bsp_servo.h"
#include"bsp_uart.h"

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

/* USER CODE BEGIN PV */
 volatile uint8_t flag_1ms=0;
 void board_self_check(void);
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void board_self_check(void)
{
uint32_t reset_flag = RCC->CSR;
__HAL_RCC_CLEAR_RESET_FLAGS();
printf("///board_self_check//\r\n");
printf("sysclok:%ld MHz\r\n",HAL_RCC_GetSysClockFreq()/1000000);
if(reset_flag & RCC_CSR_PINRSTF)
printf("reset reason: pin reset\r\n");
if(reset_flag & RCC_CSR_PORRSTF)
printf("reset source:POR/PDR POWER RESET\r\n");
else if (reset_flag&RCC_CSR_SFTRSTF)
printf("reset source: software reset\r\n");
else
printf("reset source: other\r\n");
printf("============================\r\n");
}

void Test_Servo_Range(SERVO_ID id,const char *name)
{
  printf("\r\n==test%s==\r\n",name);
  BSP_Servo_SetPulse(id,1500);
  printf("return1500us\r\n");
  HAL_Delay(500);
  printf("check the min");
  for(uint16_t p=1500;p>=500;p-=50)
  {
    BSP_Servo_SetPulse(id,p);
    printf("pilse:%dus\r\n",p);
    HAL_Delay(500);
  }
  printf("\r\n==test%s==\r\n",name);
  BSP_Servo_SetPulse(id,1500);
  printf("return1500us\r\n");
  HAL_Delay(500);
  printf("check the max");
  for(uint16_t p=1500;p<=2500;p+=50)
  {
    BSP_Servo_SetPulse(id,p);
    printf("pilse:%dus\r\n",p);
    HAL_Delay(500);
  }
  BSP_Servo_SetPulse(id, 1500);
  printf("测试完成");
}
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
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_USB_DEVICE_Init();
  BSP_Servo_InitAll();
  /* USER CODE BEGIN 2 */
board_self_check();
HAL_TIM_Base_Start_IT(&htim2);
uint32_t tick_ms=0;
uint8_t key_last=1;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  Test_Servo_Range(SERVO_CH1, "SERVO_CH1");
   Test_Servo_Range(SERVO_CH2, "SERVO_CH2") ;
   Test_Servo_Range(SERVO_CH3, "SERVO_CH3") ;
   Test_Servo_Range(SERVO_CH4, "SERVO_CH4");
  while (1)
  {
    if(flag_1ms!=0)
    {
      flag_1ms=0;
      tick_ms++;
    if((tick_ms%1000U)==0U) 
  {
    HAL_GPIO_TogglePin(GPIOA,GPIO_PIN_3);
    uint8_t key_now=HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0);
    if(key_last==1&&key_now==0)
    {
      HAL_GPIO_TogglePin(GPIOA,GPIO_PIN_3);
    }
    key_last=key_now;
  } 
}

BSP_Servo_SetPulse(SERVO_CH1, 1500);
BSP_Servo_SetPulse(SERVO_CH2, 1500);
BSP_Servo_SetPulse(SERVO_CH3, 1500);
BSP_Servo_SetPulse(SERVO_CH4, 1500);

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void
HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if(htim->Instance==TIM2)
  {flag_1ms=1;
  }
}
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
