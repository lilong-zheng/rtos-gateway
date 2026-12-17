#ifndef __MODBUS_MASTER_H
#define __MODBUS_MASTER_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

/* ================= 硬件参数（天空星核心板 + 自制底板）================= */
/* 485 走 USART2：TX=PD5, RX=PD6；方向控制脚 = PA15（自画底板 RTS 实际接 PA15） */
#define RS485_DE_PORT     GPIOA
#define RS485_DE_PIN      GPIO_PIN_15

/* ================= 传感器参数================= */
#define SENSOR_ADDR       1        /* 从站地址 */
#define REG_HUMI          0x0000   /* 湿度寄存器地址（÷10 = %RH）*/
#define REG_TEMP          0x0001   /* 温度寄存器地址（÷10 = ℃，负值补码）*/

/* 温湿度读数*/
typedef struct {
    float humidity;   /* 湿度 %RH */
    float temp;       /* 温度 ℃ */
} sensor_data_t;

void     RS485_Init(void);   /* 初始化 485 方向脚（串口本身由 CubeMX 配）*/
uint16_t Modbus_CRC16(uint8_t *data, uint16_t len);
int      Modbus_ReadRegs(uint8_t slave, uint16_t addr, uint16_t num, uint16_t *out);
int      Sensor_Read(sensor_data_t *d);

#endif
