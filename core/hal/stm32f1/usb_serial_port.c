/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：STM32F102/F103 HAL USB FSDEV 平台适配
 */
#include "stm32f1xx_hal.h"
#include "usbd_core.h"
#include "usb_serial_port.h"

#if !defined(USB_BASE) || defined(STM32F105xC) || defined(STM32F107xC)
#error "This port requires STM32F102/F103 USB FSDEV, not OTG FS"
#endif
#if !defined(PANTHER_USB_STM32F1) || !PANTHER_USB_STM32F1
#error "Enable HAL_STM32F1 in panther_config.h"
#endif

static PCD_HandleTypeDef usb_msp_handle;
static volatile bool usb_active;

static uint32_t irqSave(void) {
    uint32_t state = __get_PRIMASK();
    __disable_irq();
    __DMB();
    return state;
}

static void irqRestore(uint32_t state) {
    __DMB();
    __set_PRIMASK(state);
}

const panther_usb_serial_port_t* pantherUsbSerialPort(void) {
    static const panther_usb_serial_port_t port = {
        USB_BASE, irqSave, irqRestore, "Panther-F1-0001"
    };
    return &port;
}

/* 固定外接 1.5k 上拉的板子无需操作；可控上拉请在工程中提供同名强定义。
 * connected=false 时断开 D+ 上拉，true 时接通；必须可在 USB 初始化时调用。
 */
__weak void pantherUsbSerialPullup(bool connected) {
    (void)connected;
}

void usb_dc_low_level_init(uint8_t busid) {
    USB_ASSERT(busid == 0 && g_usbdev_bus[busid].reg_base == USB_BASE);
    usb_msp_handle.Instance = USB;
    __HAL_RCC_USB_CLK_ENABLE();
    __HAL_RCC_USB_FORCE_RESET();
    __HAL_RCC_USB_RELEASE_RESET();
    usb_active = true;
    // CubeMX MSP 提供 GPIO 和 NVIC 设置；USB 时钟必须已配置为 48 MHz。
    HAL_PCD_MspInit(&usb_msp_handle);
}

void usb_dc_low_level_deinit(uint8_t busid) {
    (void)busid;
    // 仅屏蔽 USB 外设中断；F103 的 NVIC 向量与 CAN 共享，交给板级 MSP 管理。
    USB->CNTR = USB_CNTR_FRES | USB_CNTR_PDWN;
    USB->ISTR = 0;
    usb_active = false;
    HAL_PCD_MspDeInit(&usb_msp_handle);
    __HAL_RCC_USB_CLK_DISABLE();
}

void pantherUsbSerialIrq(void) {
    if (usb_active) USBD_IRQHandler(0);
}

HAL_StatusTypeDef pantherUsbSerialPcdInit(PCD_HandleTypeDef* pcd) {
    if (pcd && pcd->Instance == USB) return HAL_OK;
    return HAL_PCD_Init(pcd);
}

void pantherUsbSerialPcdIrq(PCD_HandleTypeDef* pcd) {
    if (pcd && pcd->Instance == USB) pantherUsbSerialIrq();
    else HAL_PCD_IRQHandler(pcd);
}
