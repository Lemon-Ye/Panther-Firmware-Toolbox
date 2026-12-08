#pragma once
#include <stdbool.h>
#include "../../../libs/usb_serial/core/usb_serial_port.h"

#ifdef __cplusplus
extern "C" {
#endif
// 可选的板级 D+ 上拉控制。实现时需包含 <stdbool.h>（C）或使用 bool（C++）。
void pantherUsbSerialPullup(bool connected);
#ifdef __cplusplus
}
#endif
