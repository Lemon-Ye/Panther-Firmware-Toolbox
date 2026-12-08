/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：默认全速 USB CDC 配置
 * 说明：CDC 串口
        ├── 控制接口 0
        │   └── 通知端点 0x83：设备 → 电脑，报告状态
        └── 数据接口 1
            ├── OUT 端点 0x02：电脑 → 设备，发送串口数据
            └── IN 端点 0x81 ：设备 → 电脑，发送串口数据
 */


#include "usb_serial.h"
#include "usb_serial_port.h"

#if IS_ENA(PANTHER_USB_DEFAULT)


enum {
    USB_SERIAL_IN_EP = 0x81,        // 1000 0001
    USB_SERIAL_OUT_EP = 0x02,       // 0000 0010
    USB_SERIAL_NOTIFY_EP = 0x83,    // 1000 0011
    USB_SERIAL_PACKET_SIZE = 64
};

// 设备描述符
static const uint8_t device_descriptor[] = {
    USB_DEVICE_DESCRIPTOR_INIT(
        USB_2_0,            // USB 2.0
        0xEF,               // USB 设备类   （通用类）
        0x02,               // USB 设备子类 （通用子类）
        0x01,               // USB 设备协议 （IAD）
        PANTHER_USB_VID,    // USB 厂商 ID
        PANTHER_USB_PID,    // USB 产品 ID
        0x0100,             // USB 设备版本号
        0x01                // USB 配置数量
    )
};

// 配置描述符
static const uint8_t config_descriptor[] = {
    USB_CONFIG_DESCRIPTOR_INIT(
        9 + CDC_ACM_DESCRIPTOR_LEN, // 描述符的长度
        2,                          // 接口总数（CDC ACM 需要两个接口）
        1,                          // 配置编号（本套配置描述符的编号）
        USB_CONFIG_BUS_POWERED,     // 配置属性（总线供电）
        100                         // 最大功耗（单位：mA）
    ),
    // usb cdc acm 描述符
    CDC_ACM_DESCRIPTOR_INIT(
        0,                          // 控制接口0
        USB_SERIAL_NOTIFY_EP,       // 状态通知端点
        USB_SERIAL_OUT_EP,          // 数据 OUT 端点
        USB_SERIAL_IN_EP,           // 数据 IN 端点
        USB_SERIAL_PACKET_SIZE,     // 最大包大小
        2
    )
};



/*************************************************************************/
/******************************** 不用修改 ********************************/
/**
 * @brief 获取设备描述符
 */
static const uint8_t* deviceDescriptor(uint8_t) {
    return device_descriptor;
}

/**
 * @brief 获取配置描述符
 */
static const uint8_t* configDescriptor(uint8_t) {
    return config_descriptor;
}

/**
 * @brief 获取字符串描述符
 */
static const char* stringDescriptor(uint8_t, uint8_t index) {
    static const char language[] = {
        0x09,
        0x04
    };
    static const char* strings[] = {
        language,
        "Panther",
        PANTHER_USB_PRODUCT
    };

    if (index == 3) {
        const char* serial_number = PANTHER_USB_SERIAL_NUMBER;
        if (serial_number) return serial_number;
        const panther_usb_serial_port_t* port = pantherUsbSerialPort();
        return port && port->serial_number ? port->serial_number : "Panther-0001";
    }
    return index < ARRAY_CNT(strings) ? strings[index] : nullptr;
}


static const usb_descriptor descriptor = {
    deviceDescriptor,
    configDescriptor,
    nullptr,
    nullptr,
    stringDescriptor,
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

static uint8_t rx[PANTHER_USB_RX_SIZE];
static uint8_t tx[PANTHER_USB_TX_SIZE];
USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX static uint8_t usb_rx[USB_SERIAL_PACKET_SIZE];
USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX static uint8_t usb_tx[USB_SERIAL_PACKET_SIZE];

/**
 * @brief 获取默认配置
 */
static UsbSerial::usb_config_t defaultConfig() {
    const panther_usb_serial_port_t* port = pantherUsbSerialPort();

    return {
        0,
        port ? port->reg_base : 0,
        &descriptor,
        USB_SERIAL_IN_EP,
        USB_SERIAL_OUT_EP,
        rx,
        sizeof(rx),
        tx,
        sizeof(tx),
        usb_rx,
        usb_tx,
        sizeof(usb_rx),
        port ? port->irq_save : nullptr,
        port ? port->irq_restore : nullptr
    };
}

/**
 * @brief 默认构造函数
 */
UsbSerial::UsbSerial()
    : UsbSerial(defaultConfig()) {
}

UsbSerial usbSerial;
#endif
