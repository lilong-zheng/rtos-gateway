#ifndef TEST_STM32F4XX_HAL_H
#define TEST_STM32F4XX_HAL_H

#include <stdint.h>

typedef struct { int unused; } UART_HandleTypeDef;
typedef struct { uint32_t Pin, Mode, Pull, Speed; } GPIO_InitTypeDef;
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
enum { GPIOA = 1, GPIO_PIN_15 = 1 << 15, GPIO_PIN_RESET = 0, GPIO_PIN_SET = 1,
       GPIO_MODE_OUTPUT_PP = 1, GPIO_PULLUP = 1, GPIO_SPEED_HIGH = 3, UART_FLAG_TC = 64 };

#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_UART_CLEAR_OREFLAG(u) ((void)(u))
#define __HAL_UART_FLUSH_DRREGISTER(u) ((void)(u))
#define __HAL_UART_GET_FLAG(u, flag) test_uart_flag((u), (flag))

void HAL_GPIO_Init(int port, GPIO_InitTypeDef *init);
void HAL_GPIO_WritePin(int port, int pin, int state);
int test_uart_flag(UART_HandleTypeDef *uart, int flag);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *, uint8_t *, uint16_t, uint32_t);
HAL_StatusTypeDef HAL_UART_Receive(UART_HandleTypeDef *, uint8_t *, uint16_t, uint32_t);
void HAL_Delay(uint32_t ms);

#endif
