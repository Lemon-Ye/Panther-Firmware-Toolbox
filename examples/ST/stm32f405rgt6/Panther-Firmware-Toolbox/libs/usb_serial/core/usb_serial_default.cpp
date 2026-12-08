/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：默认 USB CDC 配置，支持 FS 及 HS/FS 双速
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
    USB_SERIAL_PACKET_SIZE = PANTHER_USB_HS ? 512 : 64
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

// 同一套接口分别生成 FS/HS 和 Other Speed 描述符，包长按当前速度选择。
#define SERIAL_CONFIG_DESC(init, mps) \
    init(9 + CDC_ACM_DESCRIPTOR_LEN, 2, 1, USB_CONFIG_BUS_POWERED, 100), \
    CDC_ACM_DESCRIPTOR_INIT(0, USB_SERIAL_NOTIFY_EP, USB_SERIAL_OUT_EP, \
                            USB_SERIAL_IN_EP, mps, 2)

static const uint8_t fs_config_descriptor[] = {
    SERIAL_CONFIG_DESC(USB_CONFIG_DESCRIPTOR_INIT, 64)
};
#if PANTHER_USB_HS
static const uint8_t hs_config_descriptor[] = {
    SERIAL_CONFIG_DESC(USB_CONFIG_DESCRIPTOR_INIT, 512)
};
static const uint8_t fs_other_descriptor[] = {
    SERIAL_CONFIG_DESC(USB_OTHER_SPEED_CONFIG_DESCRIPTOR_INIT, 64)
};
static const uint8_t hs_other_descriptor[] = {
    SERIAL_CONFIG_DESC(USB_OTHER_SPEED_CONFIG_DESCRIPTOR_INIT, 512)
};
static const uint8_t qualifier_descriptor[] = {
    USB_DEVICE_QUALIFIER_DESCRIPTOR_INIT(USB_2_0, 0xEF, 0x02, 0x01, 1)
};

static const uint8_t* qualifierDescriptor(uint8_t) {
    return qualifier_descriptor;
}

static const uint8_t* otherSpeedDescriptor(uint8_t speed) {
    return speed == USB_SPEED_HIGH ? fs_other_descriptor : hs_other_descriptor;
}
#endif
#undef SERIAL_CONFIG_DESC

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
static const uint8_t* configDescriptor(uint8_t speed) {
#if PANTHER_USB_HS
    if (speed == USB_SPEED_HIGH) return hs_config_descriptor;
#else
    (void)speed;
#endif
    return fs_config_descriptor;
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
#if PANTHER_USB_HS
    qualifierDescriptor,
    otherSpeedDescriptor,
#else
    nullptr,
    nullptr,
#endif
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
