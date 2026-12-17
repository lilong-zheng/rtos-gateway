/* STM32F407VGT6 | HSE 8 MHz, PLL 168 MHz | USART1 console, USART2 Modbus RTU */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "modbus_master.h"
#include "app_mqtt.h"
#include "rs485_diag.h"
#include "sys_arch.h"
#include "dhcp.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;   /* RS485 温湿度传感器串口 */
UART_HandleTypeDef huart1;   /* 调试串口（printf 重定向到这里）*/

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART1_UART_Init(void);

/* 联网初始化任务：必须在调度器启动后调用（tcpip_init 内部会创建线程）*/
static void Task_NetInit(void *param)
{
  (void)param;

#ifdef RS485_DIAGNOSTIC
  RS485_DiagStart();
#else
  printf("\r\n[Net] 开始初始化 lwIP + DP83848 ...\r\n");
  TCPIP_Init();
  dhcp_netconn_init();
  vTaskDelay(pdMS_TO_TICKS(1000));
  App_MqttStart();
#endif

  vTaskDelete(NULL);     /* 初始化完成，删除本任务 */
}

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_USART1_UART_Init();

  RS485_Init();             /* 初始化 485 方向控制脚（PA15，默认接收态）*/

  printf("\r\n=== STM32F407 Modbus 温湿度采集 (FreeRTOS) ===\r\n");

  xTaskCreate(Task_NetInit, "netinit", 1024, NULL, 3, NULL);  /* 联网初始化任务 */

  vTaskStartScheduler();    /* 启动 FreeRTOS 调度器，此后不再返回 */

  /* 调度器启动失败才会走到这里 */
  Error_Handler();
}

/**
  * @brief System Clock Configuration
  *        HSE 8MHz + PLL → 168MHz（阶段③联网需要，LAN8720A 走 RMII）
  *        SYSCLK=168M, HCLK=168M, APB1=42M(DIV4), APB2=84M(DIV2)
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* 使能电源时钟 + Scale1（168MHz 需要）*/
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* 外部 8MHz 晶振（天空星）+ PLL：8/8*336/2 = 168MHz */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* 选 PLL 作系统时钟，APB1=DIV4(42M)，APB2=DIV2(84M) */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }

  /* 时钟从 16M 改到 168M，重配 SysTick 保持 1ms tick（FreeRTOS 用）*/
  HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / 1000);
}

/**
  * @brief USART2 Initialization Function
  *        RS485 温湿度传感器：4800 8N1，TX=PD5 RX=PD6
  */
static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 4800;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  *        调试串口：115200 8N1，TX=PA9 RX=PA10（printf 输出到这里）
  */
static void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  *        野火霸天虎 V2 板载 RGB LED（红=PF6 绿=PF7 蓝=PF8），低电平点亮。
  *        保留早期开发板的 GPIO 初始化，当前底板请用串口查看启动状态。
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOF_CLK_ENABLE();

  GPIO_InitStruct.Pin = LED_R_Pin | LED_G_Pin | LED_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /* 常亮：低电平点亮，三个灯全亮 = 白光 */
  HAL_GPIO_WritePin(GPIOF, LED_R_Pin | LED_G_Pin | LED_B_Pin, GPIO_PIN_RESET);

  /* KEY1（PA0）按键输入：上拉，低电平 = 按下 */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  GPIO_InitStruct.Pin = KEY1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(KEY1_GPIO_Port, &GPIO_InitStruct);
}

/* printf 重定向到 USART1（配合 syscalls.c 的 _write） -----------------------*/
int __io_putchar(int ch)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 100);
  return ch;
}

int __io_getchar(void)
{
  uint8_t ch = 0;
  if (HAL_UART_Receive(&huart1, &ch, 1, 100) != HAL_OK)
    return -1;
  return ch;
}

/**
  * @brief  This function is executed in case of error occurrence.
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
