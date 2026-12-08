/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：选择工具箱使用的芯片系列及其 SDK
 * 具体芯片型号（例如 STM32F103xB、STM32F407xx、STM32H563xx）、SDK 路径和模块开关由工程配置。
 */
#pragma once

#include "../macros.h"

// 明确启用一个芯片系列
// #define HAL_STM32F1
#define HAL_STM32F4
// #define HAL_STM32H5



//////////////////////////////////////////////////////////////////////////////////
#if ENABLED_CNT(HAL_STM32F1, HAL_STM32F4, HAL_STM32H5) != 1
    #error "Enable exactly one MCU family: HAL_STM32F1, HAL_STM32F4 or HAL_STM32H5"
#elif IS_ENA(HAL_STM32F1)
    #include "stm32f1xx_hal.h"
#elif IS_ENA(HAL_STM32F4)
    #include "stm32f4xx_hal.h"
#elif IS_ENA(HAL_STM32H5)
    #include "stm32h5xx_hal.h"
#endif
