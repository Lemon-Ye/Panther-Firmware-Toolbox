/**
 * Panther Firmware Toolbox 用户配置入口
 * 可直接修改本文件；多工程共用库时，在工程中提供配置头并通过
 * PANTHER_CONFIG_HEADER 指定，例如 PANTHER_CONFIG_HEADER="panther_config.h"。
 * 具体 STM32 型号仍由工程的 STM32Fxxx 宏选择。
 */
#pragma once

// 芯片系列：只启用一个，未定义的系列视为关闭。
// #define HAL_STM32F1 1
#define HAL_STM32F4 1
// #define HAL_STM32H5 1

// USB 速度：0 = FS；1 = HS（当前支持 STM32F4 OTG_HS + 外接 ULPI PHY）。
// HS 工程须由 CubeMX 配置 ULPI 引脚、PHY 60 MHz 时钟、OTG_HS IRQ 和 MSP。
#define PANTHER_USB_HS 0

// USB CDC 默认配置
#define PANTHER_USB_DEFAULT 1   
#define PANTHER_USB_RX_SIZE (PANTHER_USB_HS ? 2048 : 256)
#define PANTHER_USB_TX_SIZE (PANTHER_USB_HS ? 2048 : 256)

// USB 设备信息
#define PANTHER_USB_VID             0xFFFF
#define PANTHER_USB_PID             0xFFFF
#define PANTHER_USB_PRODUCT         "Panther USB Serial"
#define PANTHER_USB_SERIAL_NUMBER   0

// 特殊内存布局需要时启用；默认值由 USB 模块提供。
// #define PANTHER_USB_ALIGN_SIZE 4
// #define PANTHER_USB_NOCACHE_SECTION __attribute__((section(".usb_ram")))
