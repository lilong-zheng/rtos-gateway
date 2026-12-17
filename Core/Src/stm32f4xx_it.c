/* USER CODE BEGIN Header */
/**
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines（FreeRTOS 版，由 port_stm32.py 生成）
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include "stm32f4xx_it.h"
#include "FreeRTOS.h"
#include "task.h"

/* FreeRTOS 在 port.c 里实现了 xPortSysTickHandler，但没在头文件里导出声明 */
extern void xPortSysTickHandler(void);

void NMI_Handler(void)
{
  while (1)
  {
  }
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

void MemManage_Handler(void)
{
  while (1)
  {
  }
}

void BusFault_Handler(void)
{
  while (1)
  {
  }
}

void UsageFault_Handler(void)
{
  while (1)
  {
  }
}

void DebugMon_Handler(void)
{
}

/* ---------------------------------------------------------------------------
 * SVC_Handler / PendSV_Handler 不在这里定义！
 * FreeRTOS 的 port.c 已实现 vPortSVCHandler / xPortPendSVHandler，并在
 * FreeRTOSConfig.h 里用宏改名为 CMSIS 的 SVC_Handler / PendSV_Handler。
 * 这里再定义一遍会导致链接期符号重定义。
 * --------------------------------------------------------------------------- */

void SysTick_Handler(void)
{
  HAL_IncTick();
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
  {
    xPortSysTickHandler();
  }
}

/* USER CODE BEGIN 1 */
/* 外设中断处理函数（USART1_IRQHandler 等）加在这里 */
/* USER CODE END 1 */
