# 代码来源与第三方组件

本项目基于 STM32CubeMX 工程骨架和开发板例程进行移植。Modbus 主站、采集与发布任务、串口诊断及相关配置属于项目应用部分。开发和整理过程中有使用 AI 辅助。以下组件保留各自的来源及许可条款。

| 组件 | 来源与范围 |
| --- | --- |
| STM32F4 启动文件、系统初始化 | ST 的 CMSIS Device 模板。参见 [Device 说明](LICENSES/STM32F4xx-Device.txt) 与 [Apache 2.0](LICENSES/Apache-2.0.txt)。 |
| HAL 配置和生成文件 | STM32CubeMX 与 STM32F4 HAL。保留原始文件头及 [HAL 许可说明](LICENSES/STM32F4xx-HAL.txt)。 |
| 链接脚本 | ST 的 STM32F407 链接脚本，分发条件见文件头。 |
| 网卡适配 | `Core/Net/ethernetif.c` 和对应头文件基于 ST 模板，使用范围限于 ST 制造或为 ST 制造的微控制器或微处理器。条款见文件头。 |
| lwIP 移植 | `Core/Net/sys_arch.c` 和 `arch/` 保留原有 BSD 类声明，结合板卡网络配置做过修改。 |

以下组件由使用者在构建时提供，未作为源码包分发。

- STM32F4 HAL 驱动与 CMSIS 库，参见 [STM32CubeF4](https://github.com/STMicroelectronics/STM32CubeF4)。
- [FreeRTOS](https://www.freertos.org/) V9.0.0，按该版本的 GPLv2 和 FreeRTOS 例外条款处理。
- [lwIP](https://www.nongnu.org/lwip/) 2.1.2 协议栈和 MQTT 实现。
- 基于野火开发板例程调整的板级以太网驱动、状态任务、调试宏与 lwIP 参数文件。接口与版本见 [构建说明](docs/build.md)。

本仓库没有为全部文件统一指定新的许可证。
