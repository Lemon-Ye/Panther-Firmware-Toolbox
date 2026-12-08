#include "maincpp.h"
#include "usb_serial.h"

void Main()
{
    if (!usbSerial.begin()) {
        Error_Handler();
    }

    while (1)
    {
        // 持续处理 USB 收发，不使用延时阻塞。
        usbSerial.service();

        // USB CDC 回显测试：电脑发送什么，设备就原样返回什么。
        // 发送缓冲区有空间时才读取，避免丢失待回传的数据。
        if (usbSerial.available() && usbSerial.availableForWrite()) {
            const int data = usbSerial.read();
            if (data >= 0) {
                usbSerial.write(static_cast<uint8_t>(data));
            }
        }
    }
}
