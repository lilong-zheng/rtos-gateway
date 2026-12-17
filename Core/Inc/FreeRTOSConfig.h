/* STM32F407 / FreeRTOS V9.0.0 / heap_4 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdio.h>   /* configASSERT 里用到 printf */

/* SystemCoreClock 由 HAL 根据 PLL 配置更新。 */
extern uint32_t SystemCoreClock;

/* ======================= 调度器基本配置 ======================= */
#define configUSE_PREEMPTION                    1   /* 抢占式调度 */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1   /* CM4 用 CLZ 指令选最高优先级任务 */
#define configUSE_TICKLESS_IDLE                 0   /* 不用低功耗 tickless */
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )  /* 1ms 一个 tick */
#define configMAX_PRIORITIES                    ( 6 )  /* 0(空闲)~5 */
#define configMINIMAL_STACK_SIZE                ( ( unsigned short ) 128 )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_16_BIT_TICKS                  0   /* 32 位 tick */
#define configIDLE_SHOULD_YIELD                 1   /* 空闲任务让出 CPU */
#define configUSE_TIME_SLICING                  1   /* 同优先级时间片轮转 */

/* ======================= 钩子函数 ======================= */
#define configUSE_IDLE_HOOK                     1
#define configUSE_TICK_HOOK                     0
#define configUSE_MALLOC_FAILED_HOOK            1
#define configCHECK_FOR_STACK_OVERFLOW          2   /* 栈溢出检查 */

/* ======================= 内存管理 ======================= */
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 32 * 1024 ) )  /* heap_4 */

/* ======================= 内核组件开关 ======================= */
#define configUSE_MUTEXES                       1   /* 互斥量 */
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1   /* 计数信号量 */
#define configUSE_QUEUE_SETS                    1   /* 队列集 */
#define configQUEUE_REGISTRY_SIZE               10  /* 队列注册表，方便调试 */
#define configUSE_TASK_NOTIFICATIONS            1   /* 任务通知 */
#define configUSE_EVENT_GROUPS                  1   /* 事件组 */
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         ( 2 )
#define configUSE_TRACE_FACILITY                1   /* 打开后可用 uxTaskGetSystemState */
#define configUSE_STATS_FORMATTING_FUNCTIONS    1   /* vTaskList / vTaskGetRunTimeStats */

/* ======================= CPU 使用率统计 ======================= */
#define configGENERATE_RUN_TIME_STATS           1
/* freertos_hooks.c 中的弱实现返回 0，未启用实际耗时测量。 */
extern void     vConfigureTimerForRunTimeStats( void );
extern uint32_t ulGetRunTimeCounterValue( void );
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()  vConfigureTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE()          ulGetRunTimeCounterValue()

/* ======================= 软件定时器 ======================= */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE * 2 )

/* ======================= 可选 API 开关 ======================= */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1   /* 挂起/恢复 */
#define INCLUDE_vTaskDelayUntil                 1   /* 绝对延时 */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1   /* 启动流程使用 */
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1   /* 栈使用水位 */
#define INCLUDE_xTaskGetIdleTaskHandle          1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xTimerPendFunctionCall          1
#define INCLUDE_xTaskAbortDelay                 1

/* ======================= 中断优先级 ======================= */
/* Cortex-M4 只用高 4 位表示优先级 (configPRIO_BITS = 4) */
#define configPRIO_BITS                         4
/* 内核(调度器)使用的最高中断优先级数值 —— 数值越大优先级越低。
 * PendSV/SysTick 会被设为 15(最低)，保证上下文切换不会打断其它中断。 */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
/* 调用 FromISR API 的可屏蔽中断须使用数值优先级 5 至 15。 */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* ======================= 断言 ======================= */
#define configASSERT( x )                                       \
    if( ( x ) == 0 )                                            \
    {                                                           \
        taskDISABLE_INTERRUPTS();                               \
        printf( "\r\n[FreeRTOS-ASSERT] %s:%d\r\n",              \
                __FILE__, __LINE__ );                           \
        for( ;; );                                              \
    }

/* ======================= 中断向量重映射 ======================= */
/* port.c 里 FreeRTOS 自己的上下文切换函数，改名为 CMSIS 的向量名，
 * 这样就能直接挂到启动文件的中断向量表上。
 * 注意：改名之后 stm32f4xx_it.c 里就不能再定义 SVC_Handler / PendSV_Handler，
 * 否则会符号重定义。SysTick 例外，见 stm32f4xx_it.c。 */
#define xPortPendSVHandler                      PendSV_Handler
#define vPortSVCHandler                         SVC_Handler

#endif /* FREERTOS_CONFIG_H */
