/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "usb_device.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define HEART_PERIOD      500U    /* 心跳周期，单位 ms（依赖 TIM2 1ms 中断） */
#define SERVO_ID          4U
#define ANGLE_MIN         0.0f
#define ANGLE_MAX         180.0f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* —— 跨中断/主循环共享变量，全部加 volatile —— */
volatile uint8_t  flag_1ms        = 0;
volatile uint32_t tick_ms         = 0;   /* 1ms 累加，中断里自增 */
volatile uint8_t  heart_beat_flag = 0;

float    target_angle[SERVO_ID] = {90.0f, 90.0f, 90.0f, 90.0f};
float    now_angle[SERVO_ID]    = {90.0f, 90.0f, 90.0f, 90.0f};

uint8_t  rx_buf[64];
volatile uint8_t rx_len = 0;

/* 打印/发送用缓冲改成全局 static，避免 IT 发送时栈失效 */
static char send_buf[128];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void board_self_check(void);
void Test_Servo_Range(SERVO_ID id, const char *name);
void SET_TARGET_ANGLE(char *str);
uint16_t Ang_To_Pwm(float ang);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void board_self_check(void)
{
  uint32_t reset_flag = RCC->CSR;
  __HAL_RCC_CLEAR_RESET_FLAGS();

  printf("///board_self_check//\r\n");
  printf("sysclk:%ld MHz\r\n", HAL_RCC_GetSysClockFreq() / 1000000U);

  /* 改为互斥的 if/else if 链，避免重复打印 */
  if (reset_flag & RCC_CSR_PINRSTF)
    printf("reset reason: pin reset\r\n");
  else if (reset_flag & RCC_CSR_PORRSTF)
    printf("reset reason: POR/PDR power reset\r\n");
  else if (reset_flag & RCC_CSR_SFTRSTF)
    printf("reset reason: software reset\r\n");
  else if (reset_flag & RCC_CSR_IWDGRSTF)
    printf("reset reason: watchdog reset\r\n");
  else if (reset_flag & RCC_CSR_WWDGRSTF)
    printf("reset reason: window watchdog reset\r\n");
  else if (reset_flag & RCC_CSR_LPWRRSTF)
    printf("reset reason: low power reset\r\n");
  else
    printf("reset reason: other\r\n");

  printf("============================\r\n");
}

void Test_Servo_Range(SERVO_ID id, const char *name)
{
  printf("\r\n==test %s==\r\n", name);
  BSP_Servo_SetPulse(id, 1500);
  printf("return 1500us\r\n");
  HAL_Delay(500);

  printf("check the min\r\n");
  for (uint16_t p = max_pulse[id]; p >= min_pulse[id]; p -= 50)
  {
    BSP_Servo_SetPulse(id, p);
    printf("pulse:%dus\r\n", p);
    HAL_Delay(500);
    if (p < min_pulse[id] + 50) break;   /* 防 uint16 下溢死循环 */
  }

  printf("\r\n==test %s==\r\n", name);
  BSP_Servo_SetPulse(id, 1500);
  printf("return 1500us\r\n");
  HAL_Delay(500);

  printf("check the max\r\n");
  for (uint16_t p = min_pulse[id]; p <= max_pulse[id]; p += 50)
  {
    BSP_Servo_SetPulse(id, p);
    printf("pulse:%dus\r\n", p);
    HAL_Delay(500);
  }

  BSP_Servo_SetPulse(id, 1500);
  printf("test done\r\n");
}

void SET_TARGET_ANGLE(char *str)
{
  float t[SERVO_ID];
  if (sscanf(str, "%f,%f,%f,%f", &t[0], &t[1], &t[2], &t[3]) == 4)
  {
    for (int i = 0; i < SERVO_ID ; i++)
    {
      /* 该通道对应脉宽映射到的角度上下限 */
      float lo = (min_pulse[i] - 500.0f) / (2500.0f - 500.0f) * 180.0f;
      float hi = (max_pulse[i] - 500.0f) / (2500.0f - 500.0f) * 180.0f;

      if (t[i] < lo) t[i] = lo;
      if (t[i] > hi) t[i] = hi;

      target_angle[i] = t[i];
    }
    printf("set target angle: %.2f, %.2f, %.2f, %.2f\r\n",
           target_angle[0], target_angle[1], target_angle[2], target_angle[3]);
  }
  else
  {
    printf("invalid command\r\n");
  }
}

uint16_t Ang_To_Pwm(float ang)
{
  if (ang < ANGLE_MIN) ang = ANGLE_MIN;
  if (ang > ANGLE_MAX) ang = ANGLE_MAX;
  return (uint16_t)(ang * (2500.0f - 500.0f) / 180.0f + 500.0f);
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
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */
  board_self_check();

  /* 舵机初始角度输出（一次性） */
  for (int i = 0; i < SERVO_ID; i++)
  {
    now_angle[i] = target_angle[i];
    BSP_Servo_SetPulse((SERVO_ID)i, Ang_To_Pwm(now_angle[i]));
  }

  /* 先开中断定时器，再开串口接收 */
  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_Base_Start_IT(&htim4);
  HAL_UART_Receive_IT(&huart1, &rx_buf[0], 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t last_report = 0;
  uint8_t  key_last    = 1;

  /* 若要跑自检，取消下面注释（注意会阻塞并占用舵机） */
  /*
  Test_Servo_Range(SERVO_CH1, "SERVO_CH1");
  Test_Servo_Range(SERVO_CH2, "SERVO_CH2");
  Test_Servo_Range(SERVO_CH3, "SERVO_CH3");
  Test_Servo_Range(SERVO_CH4, "SERVO_CH4");
  */

  while (1)
  {
    /* 1) 心跳打印 —— 标志位清零即可，不做阻塞 */
    if (heart_beat_flag)
    {
      heart_beat_flag = 0;
      printf("heartbeat\r\n");
    }

    /* 2) 500ms 周期上报角度（软件时间片，无 HAL_Delay 阻塞） */
    if ((tick_ms - last_report) >= 500U)
    {
      last_report = tick_ms;
      int len = sprintf(send_buf,
                        "now_angle:%.2f,%.2f,%.2f,%.2f\r\n",
                        now_angle[0], now_angle[1], now_angle[2], now_angle[3]);
      if (len > 0)
        HAL_UART_Transmit(&huart1, (uint8_t *)send_buf, (uint16_t)len, 100);
    }

    /* 3) 按键：每 1000ms 采样一次，下降沿翻转 PA3 */
    static uint32_t last_key_tick = 0;
    if ((tick_ms - last_key_tick) >= 1000U)
    {
      last_key_tick = tick_ms;
      uint8_t key_now = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);
      if (key_last == 1 && key_now == 0)
      {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_3);
      }
      key_last = key_now;
    }

    /* 4) 每轮把当前角度真正输出到舵机（按 now_angle，不再写死 1500） */
    for (int i = 0; i < SERVO_ID; i++)
    {
      BSP_Servo_SetPulse((SERVO_ID) i, Ang_To_Pwm(now_angle[i]));
    }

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
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  static uint16_t hb_cnt = 0;

  if (htim->Instance == TIM2)
  {
    flag_1ms = 1;
    tick_ms++;                       /* 时钟基准放中断，主循环无阻塞读数 */

    hb_cnt++;
    if (hb_cnt >= HEART_PERIOD)
    {
      hb_cnt = 0;
      heart_beat_flag = 1;
    }
  }

  if (htim->Instance == TIM4)
  {
    Traj_Step();                     /* 轨迹步进，中断内更新 now_angle */
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    uint8_t ch = rx_buf[rx_len];     /* 记录本次收到的字节 */

    if (ch == '\n' || ch == '\r')
    {
      rx_buf[rx_len] = '\0';
      if (rx_len > 0)                /* 空行忽略 */
        SET_TARGET_ANGLE((char *)rx_buf);
      rx_len = 0;
    }
    else if (rx_len < 63)
    {
      rx_len++;                      /* 非结束符才推进下标（关键修复） */
    }
    else
    {
      rx_len = 0;                    /* 缓冲满则丢弃，重新开始 */
    }

    HAL_UART_Receive_IT(&huart1, &rx_buf[rx_len], 1);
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
