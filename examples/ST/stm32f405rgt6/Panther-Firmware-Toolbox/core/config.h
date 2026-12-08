/** 工具箱内部配置加载与平台校验，用户参数统一放在 panther_config.h。 */
#pragma once
#include "macros.h"

#ifdef PANTHER_CONFIG_HEADER
#include PANTHER_CONFIG_HEADER
#else
#include "../panther_config.h"
#endif

#if ENABLED_CNT(HAL_STM32F1, HAL_STM32F4, HAL_STM32H5) != 1
#error "Enable exactly one MCU family in panther_config.h"
#endif
