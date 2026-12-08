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
#include "../../core/macros.h"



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
#ifdef PANTHER_USB_CONFIG_HEADER
#include PANTHER_USB_CONFIG_HEADER
#endif

#ifndef PANTHER_USB_DEFAULT
#define PANTHER_USB_DEFAULT 1   // 默认对象开关
#endif

#ifndef PANTHER_USB_RX_SIZE
#define PANTHER_USB_RX_SIZE 256 // 接收队列大小
#endif

#ifndef PANTHER_USB_TX_SIZE
#define PANTHER_USB_TX_SIZE 256 // 发送队列大小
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


