#include "modbus_master.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
    exit(EXIT_FAILURE); \
} } while (0)

UART_HandleTypeDef huart2;
static const uint8_t request[] = {1, 3, 0, 0, 0, 2, 0xC4, 0x0B};
/* 固定报文避免用被测 CRC 函数生成期望值。555 和 -123 均按十分之一编码。 */
static const uint8_t good[]  = {1, 3, 4, 0x02, 0x2B, 0xFF, 0x85, 0x0B, 0xD0};
static const uint8_t other[] = {2, 3, 4, 0x02, 0x2B, 0xFF, 0x85, 0x38, 0xD0};
static uint8_t reply[sizeof good];
static size_t offset;
static int de = -1, sends, timeouts, delays, tc_stuck, polls;

void HAL_GPIO_Init(int port, GPIO_InitTypeDef *init)
{
    CHECK(port == GPIOA && init->Pin == GPIO_PIN_15);
    CHECK(init->Mode == GPIO_MODE_OUTPUT_PP);
}

void HAL_GPIO_WritePin(int port, int pin, int state)
{
    CHECK(port == GPIOA && pin == GPIO_PIN_15);
    de = state;
}

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *uart, uint8_t *buf,
                                    uint16_t len, uint32_t ms)
{
    CHECK(uart == &huart2 && de == GPIO_PIN_SET && ms > 0);
    CHECK(len == sizeof request && memcmp(buf, request, len) == 0);
    sends++;
    offset = 0;
    polls = 0;
    return HAL_OK;
}

int test_uart_flag(UART_HandleTypeDef *uart, int flag)
{
    CHECK(uart == &huart2 && de == GPIO_PIN_SET && flag == UART_FLAG_TC);
    CHECK(++polls <= 10000);
    return !tc_stuck && polls >= 2;
}

HAL_StatusTypeDef HAL_UART_Receive(UART_HandleTypeDef *uart, uint8_t *buf,
                                   uint16_t len, uint32_t ms)
{
    CHECK(uart == &huart2 && de == GPIO_PIN_RESET && ms > 0);
    CHECK(!tc_stuck && polls >= 2);
    if (sends <= timeouts)
        return HAL_TIMEOUT;
    CHECK(offset + len <= sizeof reply);
    memcpy(buf, reply + offset, len);
    offset += len;
    return HAL_OK;
}

void HAL_Delay(uint32_t ms)
{
    CHECK(de == GPIO_PIN_RESET && ms == 20);
    delays++;
}

int main(void)
{
    uint8_t vector[] = "123456789";
    uint16_t regs[2] = {0x1234, 0x5678};
    sensor_data_t sensor = {0};

    CHECK(Modbus_CRC16(vector, 9) == 0x4B37);
    RS485_Init();
    CHECK(de == GPIO_PIN_RESET);

    memcpy(reply, good, sizeof reply);
    CHECK(Sensor_Read(&sensor) == 0 && sends == 1 && delays == 0);
    CHECK(sensor.humidity == 55.5f && sensor.temp == -12.3f);

    reply[7] ^= 1;
    CHECK(Modbus_ReadRegs(1, 0, 2, regs) == -7);
    memcpy(reply, other, sizeof reply);
    CHECK(Modbus_ReadRegs(1, 0, 2, regs) == -2);
    CHECK(regs[0] == 0x1234 && regs[1] == 0x5678);

    memcpy(reply, good, sizeof reply);
    sends = 0;
    timeouts = 2;
    sensor.temp = 0;
    CHECK(Sensor_Read(&sensor) == 0 && sends == 3 && delays == 2);
    CHECK(sensor.temp == -12.3f);

    sends = 0;
    timeouts = 3;
    CHECK(Sensor_Read(&sensor) == -1 && sends == 3);
    CHECK(de == GPIO_PIN_RESET);

    tc_stuck = 1;
    CHECK(Modbus_ReadRegs(1, 0, 2, regs) == -8);
    CHECK(de == GPIO_PIN_RESET && offset == 0);
    puts("PASS: Modbus CRC, RS485 direction, sensor, frame errors and timeout retries");
    return 0;
}
