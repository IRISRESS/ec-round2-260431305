/* bsp_led.c */
#include "bsp_led.h"
#include "main.h"  

void BSP_LED_Init(void)
{
   
    HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET); /* 低电平点亮*/
}

void BSP_LED_On(void)   { HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET); }
void BSP_LED_Off(void)  { HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET);   }
void BSP_LED_Toggle(void){ HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin); }

uint8_t BSP_LED_GetState(void)
{
    return (HAL_GPIO_ReadPin(LED_B_GPIO_Port, LED_B_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
}
