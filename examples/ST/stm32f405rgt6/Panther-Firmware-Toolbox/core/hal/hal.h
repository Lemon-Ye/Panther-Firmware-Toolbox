/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：选择工具箱使用的芯片系列及其 SDK
 * 具体芯片型号（例如 STM32F103xB、STM32F407xx、STM32H563xx）、SDK 路径和模块开关由工程配置。
 */
#pragma once

#include "../config.h"

#if IS_ENA(HAL_STM32F1)
    #include "stm32f1xx_hal.h"
#elif IS_ENA(HAL_STM32F4)
    #include "stm32f4xx_hal.h"
#elif IS_ENA(HAL_STM32H5)
    #include "stm32h5xx_hal.h"
#endif
