/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：UsbSerial 与 CherryUSB 统一配置
 */
#pragma once

// 配置会被 CherryUSB 的 C 链接头文件包含；宏库需要保留 C++ 链接。
#ifdef __cplusplus
extern "C++" {
#endif
// UsbSerial 配置
#include "../../core/config.h"



/* CherryUSB 协议栈配置 */
// 控制器数量
#define CONFIG_USBDEV_MAX_BUS               1
// 接口数量
#define CONFIG_USBDEV_MAX_INTERFACES        2
// 控制请求缓冲区大小
#define CONFIG_USBDEV_REQUEST_BUFFER_LEN    256
// USB 内存对齐
#define CONFIG_USB_ALIGN_SIZE       PANTHER_USB_ALIGN_SIZE
// USB 内存段属性
#define USB_NOCACHE_RAM_SECTION     PANTHER_USB_NOCACHE_SECTION
// 日志等级
#define CONFIG_USB_DBG_LEVEL        0
// 关闭日志输出
#define CONFIG_USB_PRINTF(...)      NOOP



/* 默认配置 */
// 用户参数已由 core/config.h 统一加载；以下仅补充默认值。

#ifndef PANTHER_USB_HS
#define PANTHER_USB_HS 0
#endif
#if PANTHER_USB_HS != 0 && PANTHER_USB_HS != 1
#error "PANTHER_USB_HS must be 0 or 1"
#endif
#if PANTHER_USB_HS
#if !IS_ENA(HAL_STM32F4)
#error "Built-in USB HS currently requires STM32F4 with an external ULPI PHY"
#endif
#define CONFIG_USB_HS
#elif defined(CONFIG_USB_HS)
#error "Configure USB speed through PANTHER_USB_HS in panther_config.h"
#endif

#ifndef PANTHER_USB_DEFAULT
#define PANTHER_USB_DEFAULT 1   // 默认对象开关
#endif

#ifndef PANTHER_USB_RX_SIZE
#define PANTHER_USB_RX_SIZE (PANTHER_USB_HS ? 2048 : 256) // 接收队列大小
#endif

#ifndef PANTHER_USB_TX_SIZE
#define PANTHER_USB_TX_SIZE (PANTHER_USB_HS ? 2048 : 256) // 发送队列大小
#endif

#ifndef PANTHER_USB_VID
#define PANTHER_USB_VID 0xFFFF  // 厂商编号
#endif

#ifndef PANTHER_USB_PID
#define PANTHER_USB_PID 0xFFFF  // 产品编号
#endif

#ifndef PANTHER_USB_PRODUCT
#define PANTHER_USB_PRODUCT "Panther USB Serial" // 设备名称
#endif

#ifndef PANTHER_USB_SERIAL_NUMBER
#define PANTHER_USB_SERIAL_NUMBER NULL  // 自定义序列号；NULL 时使用平台值或默认字符串
#endif

#ifndef PANTHER_USB_ALIGN_SIZE
#define PANTHER_USB_ALIGN_SIZE 4        // USB 内存对齐
#endif

#ifndef PANTHER_USB_NOCACHE_SECTION
#define PANTHER_USB_NOCACHE_SECTION     // USB 内存段属性
#endif

// 平台标记由统一配置推导，不需要在构建系统中重复选择。
#if IS_ENA(HAL_STM32F1)
#define PANTHER_USB_STM32F1 1
#else
#define PANTHER_USB_STM32F1 0
#endif

#if defined(PANTHER_USB_BUILD_STM32F1) && !IS_ENA(HAL_STM32F1)
#error "USB CMake platform stm32f1 conflicts with panther_config.h"
#endif
#if defined(PANTHER_USB_BUILD_STM32F4) && !IS_ENA(HAL_STM32F4)
#error "USB CMake platform stm32f4 conflicts with panther_config.h"
#endif

// STM32F102/F103 使用 512 字节 PMA，16 位数据按 32 位地址间隔访问。
#if defined(PANTHER_USB_STM32F1) && PANTHER_USB_STM32F1
#ifndef CONFIG_USBDEV_FSDEV_PMA_ACCESS
#define CONFIG_USBDEV_FSDEV_PMA_ACCESS 2
#endif
#ifndef CONFIG_USB_FSDEV_RAM_SIZE
#define CONFIG_USB_FSDEV_RAM_SIZE 512
#endif
#endif

// 配置检查
#if !IS_ENA(PANTHER_USB_DEFAULT) && !IS_DIS(PANTHER_USB_DEFAULT)
#error "PANTHER_USB_DEFAULT must be enabled or disabled (1/0, true/false, or empty)"
#endif
STATIC_ASSERT(IS_WITHIN(PANTHER_USB_RX_SIZE, 2, 0xFFFFFFFFUL), "USB RX buffer size out of range");
STATIC_ASSERT(IS_WITHIN(PANTHER_USB_TX_SIZE, 2, 0xFFFFFFFFUL), "USB TX buffer size out of range");
STATIC_ASSERT(IS_WITHIN(PANTHER_USB_VID, 0, 0xFFFF), "USB VID must fit in 16 bits");
STATIC_ASSERT(IS_WITHIN(PANTHER_USB_PID, 0, 0xFFFF), "USB PID must fit in 16 bits");
STATIC_ASSERT(PANTHER_USB_ALIGN_SIZE >= 4 &&
              !(PANTHER_USB_ALIGN_SIZE & (PANTHER_USB_ALIGN_SIZE - 1)),
              "USB alignment must be a power of two and at least four");
#ifdef __cplusplus
}
#endif


