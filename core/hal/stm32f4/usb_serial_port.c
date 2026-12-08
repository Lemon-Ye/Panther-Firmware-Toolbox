/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：STM32F4 USB 平台适配
 */
#include "stm32f4xx_hal.h"
#include "usbd_core.h"
#include "usb_dwc2_param.h"
#include "usb_serial_port.h"

static PCD_HandleTypeDef usb_msp_handle;
static volatile bool usb_active;

/**
 * @brief 保存中断状态并进入临界区
 */
static uint32_t irqSave(void) {
    const uint32_t state = __get_PRIMASK();
    __disable_irq();
    return state;
}

/**
 * @brief 恢复中断状态
 */
static void irqRestore(uint32_t state) { __set_PRIMASK(state); }

/**
 * @brief 获取 F4 平台配置
 */
const panther_usb_serial_port_t* pantherUsbSerialPort(void) {
    static const panther_usb_serial_port_t port = {
        USB_OTG_FS_PERIPH_BASE, irqSave, irqRestore, "Panther-F4-0001"
    };
    return &port;
}

/**
 * @brief 初始化 USB 硬件资源
 */
void usb_dc_low_level_init(uint8_t busid) {
    USB_ASSERT(busid == 0 && g_usbdev_bus[busid].reg_base == USB_OTG_FS_PERIPH_BASE);
    usb_msp_handle.Instance = USB_OTG_FS;
    usb_active = true;
    HAL_PCD_MspInit(&usb_msp_handle);
}

/**
 * @brief 释放 USB 硬件资源
 */
void usb_dc_low_level_deinit(uint8_t busid) {
    (void)busid;
    HAL_NVIC_DisableIRQ(OTG_FS_IRQn);
    usb_active = false;
    HAL_NVIC_ClearPendingIRQ(OTG_FS_IRQn);
    __HAL_RCC_USB_OTG_FS_FORCE_RESET();
    __HAL_RCC_USB_OTG_FS_RELEASE_RESET();
    HAL_PCD_MspDeInit(&usb_msp_handle);
}

/**
 * @brief 转发 USB 中断
 */
void pantherUsbSerialIrq(void) {
    if (usb_active) USBD_IRQHandler(0);
}

/**
 * @brief CubeMX 初始化调用的编译期替代；FS 控制器交给 CherryUSB 管理。
 */
HAL_StatusTypeDef pantherUsbSerialPcdInit(PCD_HandleTypeDef* pcd) {
    if (pcd && pcd->Instance == USB_OTG_FS) return HAL_OK;
    return HAL_PCD_Init(pcd);
}

/**
 * @brief CubeMX IRQ 中 HAL 调用的编译期替代；其他控制器仍交给 HAL。
 */
void pantherUsbSerialPcdIrq(PCD_HandleTypeDef* pcd) {
    if (pcd && pcd->Instance == USB_OTG_FS) {
        pantherUsbSerialIrq();
    } else {
        HAL_PCD_IRQHandler(pcd);
    }
}

/**
 * @brief 设置 PHY 和 FIFO 参数
 */
void dwc2_get_user_params(uint32_t reg_base, struct dwc2_user_params* params) {
    USB_ASSERT(reg_base == USB_OTG_FS_PERIPH_BASE);
    OBJ_ZERO(*params);
    params->phy_type = DWC2_PHY_TYPE_PARAM_FS;
    params->total_fifo_size = 320;
    params->device_rx_fifo_size = 208;
    params->device_tx_fifo_size[0] = 16;
    params->device_tx_fifo_size[1] = 64;
    params->device_tx_fifo_size[2] = 16;
    params->device_tx_fifo_size[3] = 16;
#if defined(STM32F446xx) || defined(STM32F469xx) || defined(STM32F479xx) || \
    defined(STM32F412Zx) || defined(STM32F412Vx) || defined(STM32F412Rx) || \
    defined(STM32F412Cx) || defined(STM32F413xx) || defined(STM32F423xx)
    params->device_gccfg = (1U << 16);
    params->b_session_valid_override = true;
#else
    params->device_gccfg = (1U << 16) | (1U << 21);
#endif
}

/**
 * @brief 控制器初始化忙等延时
 */
void usbd_dwc2_delay_ms(uint8_t ms) {
    volatile uint32_t count = SystemCoreClock / 1000U * ms;
    while (count--) { __NOP(); }
}

/**
 * @brief 获取 CPU 时钟频率
 */
uint32_t usbd_dwc2_get_system_clock(void) { return SystemCoreClock; }
