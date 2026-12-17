/* FreeRTOS 钩子函数（由 port_stm32.py 生成，均为弱定义，可用强定义覆盖） */
#include "FreeRTOS.h"
#include "task.h"

__attribute__((weak)) void vApplicationIdleHook(void)
{
}

__attribute__((weak)) void vApplicationMallocFailedHook(void)
{
  for (;;)
  {
  }
}

__attribute__((weak)) void vApplicationStackOverflowHook(TaskHandle_t xTask,
                                                         char *pcTaskName)
{
  (void)xTask;
  (void)pcTaskName;
  for (;;)
  {
  }
}

/* 运行统计钩子：默认返回 0（统计恒为 0%）。需要真实数据时，用某个硬件定时器
 * （如 TIM6）自己实现 vConfigureTimerForRunTimeStats / ulGetRunTimeCounterValue。 */
__attribute__((weak)) void vConfigureTimerForRunTimeStats(void)
{
}

__attribute__((weak)) uint32_t ulGetRunTimeCounterValue(void)
{
  return 0;
}
