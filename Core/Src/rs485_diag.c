#include "rs485_diag.h"
#include "modbus_master.h"
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

extern UART_HandleTypeDef huart2;   /* USART2：485，4800 8N1 */
extern UART_HandleTypeDef huart1;   /* USART1：调试串口（用它的接收来切阶段） */

/* 方向脚：与 modbus_master.h 一致（当前底板 RTS 接 PA15） */
#define DE_HIGH()  HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_SET)
#define DE_LOW()   HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_RESET)

/*
 * 485 硬件链路自检（串口切换版）：
 *   在串口助手里发任意字符（如回车）进入下一阶段，每阶段一直保持，慢慢测。
 *   SP3485 成品模块对外引脚：VCC GND RX TX RTS（DE/RE 内部短接为 RTS）。
 *
 *   阶段A：PA15 固定高（发送态）→ 测模块 RTS 脚应≈3.3V
 *   阶段B：PA15 固定低（接收态）→ 测模块 RTS 脚应≈0V
 *   阶段C：PA15 高 + 持续发 0x55 → 测模块 RX 脚(接PD5)有波形、A/B 端有差分输出
 *   阶段D：PA15 低 + 接收监听   → 打印收到的字节（对应模块 TX 脚→PD6）
 */
static const char *s_help[] = {
    "\r\n[A] PA15=高(发送态)。测模块 RTS 脚 → 应 3.3V 左右\r\n",
    "\r\n[B] PA15=低(接收态)。测模块 RTS 脚 → 应 0V 左右\r\n",
    "\r\n[C] 持续发0x55。测模块 RX 脚(接PD5) → 直流档约1.6V(有波形)；A/B 端应有差分输出\r\n",
    "\r\n[D] 接收监听。若对方/传感器发数据，下面打印收到的字节\r\n",
};

static void Task_Diag(void *param)
{
    (void)param;
    vTaskDelay(pdMS_TO_TICKS(1500));   /* 等系统/串口稳定 */

    printf("\r\n======================================================\r\n");
    printf("  485 自检（串口切换）：串口发任意字符(如回车)进入下一阶段\r\n");
    printf("  A→B→C→D→A 循环，每阶段一直保持。模块脚：VCC GND RX TX RTS\r\n");
    printf("======================================================\r\n");

    uint8_t stage = 0;
    DE_HIGH();                       /* 上电默认阶段A */
    printf("%s", s_help[0]);

    for (;;)
    {
        /* 调试串口收到字符 → 切到下一阶段 */
        uint8_t c;
        if (HAL_UART_Receive(&huart1, &c, 1, 0) == HAL_OK) {
            stage = (stage + 1) % 4;
            printf("%s", s_help[stage]);
            if (stage == 3) {        /* 进入接收监听前清残留 */
                __HAL_UART_CLEAR_OREFLAG(&huart2);
                (void)__HAL_UART_FLUSH_DRREGISTER(&huart2);
            }
            /* 清掉本次发送的残留（如回车的 \r\n），避免一次切两阶段 */
            vTaskDelay(pdMS_TO_TICKS(50));
            __HAL_UART_CLEAR_OREFLAG(&huart1);
            (void)__HAL_UART_FLUSH_DRREGISTER(&huart1);
        }

        /* 按当前阶段执行（一直保持，直到下次收到字符） */
        switch (stage) {
        case 0:                      /* A：方向脚高 */
            DE_HIGH();
            vTaskDelay(pdMS_TO_TICKS(20));
            break;
        case 1:                      /* B：方向脚低 */
            DE_LOW();
            vTaskDelay(pdMS_TO_TICKS(20));
            break;
        case 2: {                    /* C：持续发 0x55 */
            DE_HIGH();
            uint8_t b = 0x55;
            HAL_UART_Transmit(&huart2, &b, 1, 20);
            break;
        }
        case 3: {                    /* D：接收监听 */
            DE_LOW();
            uint8_t rx;
            if (HAL_UART_Receive(&huart2, &rx, 1, 50) == HAL_OK)
                printf("    收到字节: 0x%02X\r\n", rx);
            break;
        }
        }
    }
}

void RS485_DiagStart(void)
{
    xTaskCreate(Task_Diag, "485diag", 512, NULL, 3, NULL);
}
