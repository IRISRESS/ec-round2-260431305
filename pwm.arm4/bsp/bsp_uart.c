#include "bsp_uart.h"
#include "stm32f1xx_hal.h"
extern UART_HandleTypeDef huart1;

/**
 * @brief GCC环境printf底层重定向
 */
int __io_putchar(int ch)
{
    uint8_t c = (uint8_t)ch;
    HAL_UART_Transmit(&huart1, &c, 1, 0xFFFFU);
    return ch;
}

int fputc(int ch, FILE *f)
{
    return __io_putchar(ch);
}