# Modbus 主站本机测试

在仓库根目录用 GCC 或 Clang 运行（Linux、macOS 或 Cygwin）。

```sh
cc -std=c11 -Wall -Wextra -Itests -ICore/Inc tests/test_modbus.c Core/Src/modbus_master.c -o /tmp/test_modbus && /tmp/test_modbus
```

测试直接编译 `modbus_master.c`，用 HAL 桩模拟 GPIO、串口和延时。覆盖标准 CRC16 向量、读寄存器请求、负温度解析、坏 CRC、从站地址不符、两次超时后恢复、三次超时后退出，以及发送未完成时切回接收态。

地址错误用例会输出一行“地址不符”。最后出现 `PASS` 且退出码为 0 即通过。实际总线时序和传感器读数需上板验证。
