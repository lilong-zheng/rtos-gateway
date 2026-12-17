#include "modbus_master.h"
#include <stdio.h>

/* RS485 使用 USART2。 */
extern UART_HandleTypeDef huart2;

/* 485 方向控制：DE 拉高 = 发送，拉低 = 接收 */
#define RS485_TX()  HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_SET)
#define RS485_RX()  HAL_GPIO_WritePin(RS485_DE_PORT, RS485_DE_PIN, GPIO_PIN_RESET)

/* 初始化 485 方向控制脚，默认进入接收模式 */
void RS485_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin   = RS485_DE_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_HIGH;
    HAL_GPIO_Init(RS485_DE_PORT, &gpio);

    RS485_RX();   /* 平时处于接收态，等传感器应答 */
}

/* Modbus CRC16 校验，多项式 0xA001，结果低字节在前 */
uint16_t Modbus_CRC16(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}

/* 读保持寄存器（功能码 03）
 * 返回 0=成功，负数=错误（-1超时 -2地址错 -7CRC错 等）
 */
int Modbus_ReadRegs(uint8_t slave, uint16_t addr, uint16_t num, uint16_t *out)
{
    uint8_t  tx[8];
    uint8_t  rx[64];
    uint16_t crc;

    /* ---- 1. 组帧：地址 + 03 + 起始地址(2) + 数量(2) + CRC(2) ---- */
    tx[0] = slave;
    tx[1] = 0x03;
    tx[2] = (addr >> 8) & 0xFF;
    tx[3] = addr & 0xFF;
    tx[4] = (num >> 8) & 0xFF;
    tx[5] = num & 0xFF;
    crc   = Modbus_CRC16(tx, 6);
    tx[6] = crc & 0xFF;        /* CRC 低字节在前 */
    tx[7] = crc >> 8;

    /* ---- 2. 发送：先清除上一轮残留字节和溢出错误，避免误当成本次应答 ---- */
    __HAL_UART_CLEAR_OREFLAG(&huart2);
    (void)__HAL_UART_FLUSH_DRREGISTER(&huart2);
    RS485_TX();
    HAL_UART_Transmit(&huart2, tx, 8, 100);
    /* 等最后一位发完再切方向（加超时，防止串口异常时死循环） */
    uint32_t tc_wait = 10000;
    while (!__HAL_UART_GET_FLAG(&huart2, UART_FLAG_TC)) {
        if (--tc_wait == 0) {
            RS485_RX();
            return -8;   /* 发送完成超时 */
        }
    }
    RS485_RX();

    /* ---- 3. 收应答：先收 2 字节头（地址 + 功能码）---- */
    if (HAL_UART_Receive(&huart2, rx, 2, 100) != HAL_OK)
        return -1;                          /* 超时 / 无应答 */

    if (rx[0] != slave) {
        printf("[MODBUS] 地址不符: 期望0x%02X 实际0x%02X, 功能码0x%02X\r\n",
               slave, rx[0], rx[1]);
        return -2;                          /* 地址不符 */
    }

    if (rx[1] & 0x80) {                     /* 异常帧：功能码最高位为 1 */
        uint8_t err;
        HAL_UART_Receive(&huart2, &err, 1, 100);
        return -(100 + err);
    }

    if (rx[1] != 0x03)
        return -3;                          /* 功能码不符 */

    if (HAL_UART_Receive(&huart2, &rx[2], 1, 100) != HAL_OK)   /* 收"字节数" */
        return -4;

    if (rx[2] != num * 2)
        return -5;                          /* 数据长度不符 */

    if (HAL_UART_Receive(&huart2, &rx[3], rx[2] + 2, 100) != HAL_OK)  /* 数据 + CRC */
        return -6;

    /* ---- 4. 校验 CRC（重算除 CRC 外的整帧）---- */
    uint16_t total = 3 + rx[2];             /* 地址+功能码+字节数+数据 的长度 */
    crc = Modbus_CRC16(rx, total);
    uint16_t rx_crc = rx[total] | (rx[total + 1] << 8);
    if (crc != rx_crc)
        return -7;                          /* CRC 校验失败 */

    /* ---- 5. 解析（大端：高字节在前）---- */
    for (uint16_t i = 0; i < num; i++)
        out[i] = (rx[3 + i * 2] << 8) | rx[3 + i * 2 + 1];

    return 0;
}

/* 读一次温湿度并 ÷10 换算 */
int Sensor_Read(sensor_data_t *d)
{
    uint16_t regs[2];
    int ret;

    /* 面包板/现场干扰可能损坏单帧，失败后快速重试，连续 3 次失败才上报错误 */
    for (uint8_t attempt = 0; attempt < 3; attempt++) {
        ret = Modbus_ReadRegs(SENSOR_ADDR, REG_HUMI, 2, regs);
        if (ret == 0)
            break;
        HAL_Delay(20);
    }
    if (ret != 0)
        return ret;

    d->humidity = (int16_t)regs[0] / 10.0f;   /* 湿度 ÷10 */
    d->temp     = (int16_t)regs[1] / 10.0f;   /* 温度 ÷10，int16 处理负值补码 */
    return 0;
}
