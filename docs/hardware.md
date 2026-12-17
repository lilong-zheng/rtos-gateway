# 接线与检查

先断电核对电源与模块丝印。MCU 接口使用 3.3 V 逻辑。变送器按铭牌独立供电，原型使用 12 V。变送器电源和 MCU 的 3.3 V 引脚要分开。

## 底板与模块位置

![同一方向对照自制空底板和装配后的网关，核心板在左，网口在右上，红色 RS485 模块在右下](images/baseboard-assembly.jpg)

左图为空底板，右图为装配后的网关。左侧安装天空星 STM32F407VGT6 核心板，右上角 U2 接以太网模块，右下角 U3 接 RS485 模块。

沿 U3 右侧的 B、A 丝印找到板边引脚，分别接变送器的 B、A 端子。可对照[变送器接线近照](images/gateway-prototype.jpg)，接线时以两端丝印为准。

### 引脚对应关系

| 功能 | MCU 端 | 模块端 |
| --- | --- | --- |
| 日志 | PA9 / USART1_TX，PA10 / USART1_RX | 串口适配器 RX、TX，GND 共地 |
| 485 发送 | PD5 / USART2_TX | SP3485 模块 RXD（DI） |
| 485 接收 | PD6 / USART2_RX | SP3485 模块 TXD（RO） |
| 485 方向 | PA15 | RTS，高电平发送，低电平接收 |
| 485 总线 | SP3485 A、B | 温湿度变送器 A、B |
| RMII 时钟 | PA1 / REF_CLK | DP83848 模块提供 50 MHz 输入 |
| PHY 管理 | PA2、PC1 | MDIO、MDC |
| 以太网接收 | PA7、PC4、PC5 | CRS_DV、RXD0、RXD1 |
| 以太网发送 | PB11、PB12、PB13 | TX_EN、TXD0、TXD1 |
| SWD | PA13、PA14、GND | DAP-Link 的 SWDIO、SWCLK、GND |

[方向引脚定义](../Core/Inc/modbus_master.h) 和 [串口引脚配置](../Core/Src/stm32f4xx_hal_msp.c) 对应当前 PCB。早期霸天虎 V2 采用 25 MHz 晶振、LAN8720A 和 PC0 方向脚，不能直接套用上表。当前配置里的 `LAN8720_PHY_ADDRESS` 沿用旧宏名，数值 1 对应 DP83848。

## 复位后按顺序检查

1. 接好网线，打开 115200 8N1 串口并开启接收时间戳。复位后查看 PHY 地址 1 的标识，DP83848 通常读到 `0x2000` 和 `0x5C9x`。若全是 0 或 0xFFFF，检查供电、参考时钟以及 MDIO/MDC。
2. 用同网段电脑检查板卡的 IPv4 连通性。当前适配层默认静态 IP。外部状态任务打印的 `[DHCP]` 只表示当前地址，不能用作动态分配成功的证据。
3. 查看 `[SENSOR]` 温湿度。连续读失败可检查从站地址 1、4800 8N1、A/B 极性和 PA15 方向控制。返回码 `-1` 表示等待应答头超时，`-2` 表示从站地址不符，`-7` 表示 CRC 不匹配。
4. 用同一个 MQTT 服务的订阅端核对 `temp` 和 `humi`。串口的发布日志只说明发布请求已被接受，收到新消息才能验证订阅端的结果。

## 独立检查 RS485

构建时打开 `RS485_DIAGNOSTIC`，在单独的测试总线上使用。这个模式只运行 [串口诊断](../Core/Src/rs485_diag.c)，不启动 MQTT。USART1 每收到一个字节就切换一次，串口助手关闭自动附加回车和换行。

| 阶段 | 预期现象 |
| --- | --- |
| A | PA15 为高电平 |
| B | PA15 为低电平 |
| C | 连续发送 0x55，可在 PD5 和收发器端观察波形 |
| D | 切换到接收，打印收到的字节 |

## 查看引脚复用

使用 [OpenOCD 配置](../openocd.cfg) 和 CMSIS-DAP 连接后，在仓库根目录开两个终端，先执行 `openocd -f openocd.cfg`，再运行下列命令。

```sh
arm-none-eabi-gdb -nx -batch -x tools/check-pins.gdb
```

[脚本](../tools/check-pins.gdb) 读取 GPIO 和以太网寄存器。PA2 的 AFRL 第 11–8 位应为 0xB，PD5 与 PD6 的 AFRL 第 27–20 位应为 0x77。读取期间会短暂停核，测量轮询或重连时请关闭调试会话。
