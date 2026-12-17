cmake_minimum_required(VERSION 3.22)
project(rtos_gateway LANGUAGES C ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(RS485_DIAGNOSTIC "Run isolated RS485 checks instead of the network and sensor tasks" OFF)

# Keep the local SDK outside this repository. The Ethernet driver uses the legacy HAL API.
set(GATEWAY_SDK "$ENV{GATEWAY_SDK}" CACHE PATH "STM32F407 SDK and board support root")
if(NOT GATEWAY_SDK)
    message(FATAL_ERROR "Specify -DGATEWAY_SDK=<sdk-root>. See docs/build.md for the required files.")
endif()
file(TO_CMAKE_PATH "${GATEWAY_SDK}" SDK)
set(HAL "${SDK}/Drivers/STM32F4xx_HAL_Driver")
set(OS "${SDK}/Middlewares/FreeRTOS/Source")
set(LWIP "${SDK}/LwIP")
set(BSP "${SDK}/Core/Net")
foreach(dep IN ITEMS "${HAL}/Inc/stm32f4xx_hal_eth.h" "${OS}/tasks.c" "${LWIP}/apps/mqtt/mqtt.c"
                    "${BSP}/bsp_eth.c" "${BSP}/bsp_eth.h" "${BSP}/dhcp.h" "${BSP}/dhcp.c"
                    "${BSP}/debug.h" "${BSP}/lwipopts.h")
    if(NOT EXISTS "${dep}")
        message(FATAL_ERROR "Missing ${dep}. See docs/build.md")
    endif()
endforeach()
file(STRINGS "${HAL}/Inc/stm32f4xx_hal_eth.h" eth_api REGEX "HAL_ETH_DMATxDescListInit")
if(NOT eth_api)
    message(FATAL_ERROR "Legacy STM32F4 HAL ETH API required. See docs/build.md")
endif()

# Use a relative linker script path to accommodate spaces in the workspace.
configure_file(STM32F407xx_FLASH.ld STM32F407xx_FLASH.ld COPYONLY)
add_executable(rtos_gateway
    startup_stm32f407xx.s
    Core/Src/main.c
    Core/Src/modbus_master.c
    Core/Src/app_mqtt.c
    Core/Src/rs485_diag.c
    Core/Src/freertos_hooks.c
    Core/Src/stm32f4xx_hal_msp.c
    Core/Src/stm32f4xx_it.c
    Core/Src/system_stm32f4xx.c
    Core/Src/syscalls.c
    Core/Src/sysmem.c
    Core/Net/sys_arch.c
    Core/Net/ethernetif.c
    "${BSP}/dhcp.c"
    "${BSP}/bsp_eth.c"
)
target_compile_definitions(rtos_gateway PRIVATE STM32F407xx USE_HAL_DRIVER
    $<$<CONFIG:Debug>:DEBUG> $<$<BOOL:${RS485_DIAGNOSTIC}>:RS485_DIAGNOSTIC>)
target_include_directories(rtos_gateway PRIVATE
    Core/Inc Core/Net Core/Net/arch
    "${HAL}/Inc" "${HAL}/Inc/Legacy"
    "${SDK}/Drivers/CMSIS/Include" "${SDK}/Drivers/CMSIS/Device/ST/STM32F4xx/Include"
    "${OS}/include" "${OS}/portable/GCC/ARM_CM4F"
    "${LWIP}/include" "${BSP}"
)

set(hal_sources
    stm32f4xx_hal_rcc.c
    stm32f4xx_hal_rcc_ex.c
    stm32f4xx_hal_flash.c
    stm32f4xx_hal_flash_ex.c
    stm32f4xx_hal_flash_ramfunc.c
    stm32f4xx_hal_gpio.c
    stm32f4xx_hal_uart.c
    stm32f4xx_hal_dma_ex.c
    stm32f4xx_hal_dma.c
    stm32f4xx_hal_pwr.c
    stm32f4xx_hal_pwr_ex.c
    stm32f4xx_hal_cortex.c
    stm32f4xx_hal.c
    stm32f4xx_hal_exti.c
    stm32f4xx_hal_eth.c
)
list(TRANSFORM hal_sources PREPEND "${HAL}/Src/")

set(freertos_sources
    tasks.c
    queue.c
    list.c
    timers.c
    event_groups.c
    portable/GCC/ARM_CM4F/port.c
    portable/MemMang/heap_4.c
)
list(TRANSFORM freertos_sources PREPEND "${OS}/")

set(lwip_sources
    core/init.c
    core/def.c
    core/dns.c
    core/inet_chksum.c
    core/ip.c
    core/mem.c
    core/memp.c
    core/netif.c
    core/pbuf.c
    core/raw.c
    core/stats.c
    core/sys.c
    core/altcp.c
    core/altcp_alloc.c
    core/altcp_tcp.c
    core/tcp.c
    core/tcp_in.c
    core/tcp_out.c
    core/timeouts.c
    core/udp.c
    core/ipv4/autoip.c
    core/ipv4/dhcp.c
    core/ipv4/etharp.c
    core/ipv4/icmp.c
    core/ipv4/igmp.c
    core/ipv4/ip4.c
    core/ipv4/ip4_addr.c
    core/ipv4/ip4_frag.c
    api/api_lib.c
    api/api_msg.c
    api/err.c
    api/if_api.c
    api/netbuf.c
    api/netdb.c
    api/netifapi.c
    api/sockets.c
    api/tcpip.c
    netif/ethernet.c
    apps/mqtt/mqtt.c
)
list(TRANSFORM lwip_sources PREPEND "${LWIP}/")

target_sources(rtos_gateway PRIVATE ${hal_sources} ${freertos_sources} ${lwip_sources})
target_link_libraries(rtos_gateway PRIVATE m)
set_property(TARGET rtos_gateway APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/STM32F407xx_FLASH.ld")
add_custom_command(TARGET rtos_gateway POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:rtos_gateway> rtos_gateway.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:rtos_gateway> rtos_gateway.bin
    VERBATIM)
