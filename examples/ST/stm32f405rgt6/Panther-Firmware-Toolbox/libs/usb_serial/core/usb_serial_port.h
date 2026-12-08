/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：USB 平台接口
 */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uintptr_t reg_base;             // USB 控制器基地址
    uint32_t (*irq_save)(void);     // 保存并屏蔽中断
    void (*irq_restore)(uint32_t);  // 恢复中断状态
    const char* serial_number;      // 设备序列号
} panther_usb_serial_port_t;

// 获取平台配置，不启动硬件
const panther_usb_serial_port_t* pantherUsbSerialPort(void);

// 转发 USB 中断
void pantherUsbSerialIrq(void);

#ifdef __cplusplus
}
#endif
