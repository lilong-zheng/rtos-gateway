# 固件构建与订阅

本仓库可以独立运行 [Modbus 本机测试](../tests/README.md)。完整固件采用外部 SDK 构建，只有仓库中的文件无法链接生成固件。

## 依赖

使用 CMake 3.22 以上版本、Ninja、Arm GNU Toolchain（`arm-none-eabi-gcc`、`arm-none-eabi-objcopy` 和 newlib-nano）。将它们的可执行程序目录加入 PATH。

将 `GATEWAY_SDK` 指向下列目录共同的父目录。SDK 与本仓库分开保存。

```text
<SDK>/
├── Drivers/
│   ├── CMSIS/{Include,Device/ST/STM32F4xx/Include}
│   └── STM32F4xx_HAL_Driver/{Inc,Src}
├── Middlewares/FreeRTOS/Source/
├── LwIP/{api,apps/mqtt,core,include,netif}
└── Core/Net/
    ├── bsp_eth.c, bsp_eth.h
    ├── dhcp.c, dhcp.h
    ├── debug.h
    └── lwipopts.h
```

- 原工程的 HAL 基线为 1.8.5，但以太网驱动使用旧版 API。需同时提供兼容的头文件和实现，包含 `HAL_ETH_DMATxDescListInit`、`HAL_ETH_TransmitFrame` 和 `HAL_ETH_GetReceivedFrame`。仅替换某个头文件无法解决接口差异。
- FreeRTOS V9.0.0 使用 GCC/ARM_CM4F 移植层与 `heap_4.c`。lwIP 2.1.2 使用 IPv4、DNS、TCP 和 MQTT。
- 板级目录依赖原工程对 DP83848 的适配，包括 RMII 引脚、PHY 初始化、以太网收发缓冲区和状态任务。通用芯片库不包含这些板级修改。多台板卡共用网络时还需在板级支持包中分配不同的 MAC 地址。
- 所有源码清单在 [CMakeLists.txt](../CMakeLists.txt)。应用文件来自仓库本身，外部依赖不会自动下载。

## 配置与编译

[示例配置](../Core/Inc/gateway_example.h) 在隔离局域网中使用静态地址 `192.168.10.20/24`、网关 `192.168.10.1`、MQTT 服务器 `192.168.10.10:1883`。第一次使用时，复制为同目录的 `gateway_local.h`，按实际网络填写，注意 IP 和客户端 ID 唯一。该文件已被 Git 忽略。更换网络配置文件后执行一次干净构建。

在仓库根目录运行命令，将示例路径替换为 SDK 根目录。

```sh
cmake --preset Debug -DGATEWAY_SDK="/path/to/sdk"
cmake --build --preset Debug --clean-first
```

输出为 `build/Debug/rtos_gateway.elf`、`.hex`、`.bin` 和链接映射文件。将两条命令中的 `Debug` 都替换成 `Release` 即可得到体积优化版本。

如需检查 485 方向控制与收发，请用单独的输出目录编译 [诊断模式](hardware.md)。

```sh
cmake --preset Debug -B build/diagnostic -DGATEWAY_SDK="/path/to/sdk" -DRS485_DIAGNOSTIC=ON
cmake --build build/diagnostic
```

## 在浏览器中查看读数

打开本地 [web/index.html](../web/index.html)，填写服务端 MQTT WebSocket 地址与主题，点击“连接”。网页不依赖 CDN，也不会自动连接。

- 固件使用 TCP 端口 1883。网页需要同一服务另外提供 WebSocket 入口。若服务在电脑本机运行，示例入口为 `ws://localhost:8083/mqtt`。不同服务的端口、路径可能不同。
- 默认主题为 `demo/stm32f407/sensor`。网页只支持匿名 MQTT 3.1.1 单主题订阅，不发布数据。服务没有 WebSocket 入口时，可使用 MQTTX 等客户端通过 TCP 订阅。
- 网页记录的是浏览器接收时间。发布未使用 retain，订阅后需要等待新数据。网页刷新或开启新连接会清空当前记录。

## 构建记录

使用原工程外部依赖、Arm GCC 14.3.1、CMake 4.3.1 和 Ninja 1.13.2 交叉编译。下表是链接器报告，不代表运行时栈余量或实测性能。

| 版本 | Flash 占用 | 主 RAM 分配 |
| --- | ---: | ---: |
| Debug | 114,364 B | 110,712 B |
| Release | 74,660 B | 110,696 B |
| Debug，RS485 诊断 | 39,344 B | 35,848 B |

外部 `bsp_eth.c` 仍有两处编译警告，涉及日志中整数格式与未调用的复位函数。上板前请核对 [引脚和供电](hardware.md)。
