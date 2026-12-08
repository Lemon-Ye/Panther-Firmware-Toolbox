/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：基于 CherryUSB 的通用 USB CDC ACM 串口类
 * 特性：非阻塞读写、环形缓冲、异步 USB 传输，支持单核裸机和 RTOS
 * 说明：
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "../usb_config.h"
#include "../../serial/lwrb/lwrb.h"
#include "usbd_core.h"
#include "usbd_cdc_acm.h"

class UsbSerial {
public:

    // 默认提供USB配置
#if IS_ENA(PANTHER_USB_DEFAULT)
    UsbSerial();
#endif

    struct usb_config_t {
        uint8_t busid;                      // USB 控制器编号，0~CONFIG_USBDEV_MAX_BUS-1
        uintptr_t reg_base;                 // USB 控制器寄存器基地址
        const usb_descriptor* descriptor;   // USB 描述符
        uint8_t in_ep;                      // bulk IN
        uint8_t out_ep;                     // bulk OUT
        uint8_t* rx_buf;                    // 接收环形缓冲区
        size_t rx_size;                     // 大小
        uint8_t* tx_buf;                    // 发送环形缓冲区
        size_t tx_size;                     // 大小
        uint8_t* rx_usb_buf;                // USB 接收缓冲区
        uint8_t* tx_usb_buf;                // USB 发送缓冲区   
        size_t usb_buf_size;                // USB 缓冲区大小，必须大于等于 max(in_mps, out_mps)
        uint32_t (*irq_save)();             
        void (*irq_restore)(uint32_t);      
    };

    explicit UsbSerial(const usb_config_t& config);
    ~UsbSerial();
    UsbSerial(const UsbSerial&) = delete;
    UsbSerial& operator=(const UsbSerial&) = delete;

    bool begin();                       // 初始化 USB 控制器
    void end();                         // 停止 USB 控制器
    void service();                     // 主循环调用
    bool connected() const;             // 电脑端已连接并枚举成功检查
    int read();                         // 读取一个字节
    int peek() const;                   // 查看下一字节
    size_t read(uint8_t* data, size_t size);        // 读取
    size_t write(uint8_t data);                     // 写入一个字节
    size_t write(const uint8_t* data, size_t size); // 返回实际入队字节数
    size_t write(const char* text);         // 发送字符串，不含结尾的空字符
    size_t print(const char* text);         // 打印字符串
    size_t println(const char* text = "");  // 打印字符串并追加 \r\n
    size_t available() const;           // 查询可读字节数
    size_t availableForWrite() const;   // 查询当前可写字节数
    bool txIdle() const;                // 软件队列及当前 USB 传输均为空
    void clearRx();                     // 清空软件接收缓冲区，不取消 USB 接收
    size_t rxDropped() const;           // 软件接收缓冲区溢出丢弃的字节数
    uint32_t errorCount() const;        // 初始化、提交失败及异常完成次数

private:
    class Guard {
    public:
        explicit Guard(const UsbSerial& serial);
        ~Guard();
    private:
        const UsbSerial& serial_;
        uint32_t state_;
    };
    enum class TxState { Idle, Data, ZlpPending, Zlp };
    usb_config_t cfg_;
    lwrb_t rx_{};
    lwrb_t tx_{};
    usbd_interface interfaces_[2]{};
    usbd_endpoint in_{};
    usbd_endpoint out_{};
    bool initialized_ = false;
    bool configured_ = false;
    bool suspended_ = false;
    bool rx_busy_ = false;
    bool fault_ = false;
    TxState tx_state_ = TxState::Idle;
    size_t tx_count_ = 0;
    uint16_t in_mps_ = 0;
    uint16_t out_mps_ = 0;
    size_t rx_dropped_ = 0;
    uint32_t errors_ = 0;

    bool validConfig() const;
    bool ready() const;
    void receive();                     // 以下内部函数均在临界区内调用
    void transmit();
    void resetTransfers();
    static UsbSerial* owners_[CONFIG_USBDEV_MAX_BUS];
    static void eventCallback(uint8_t busid, uint8_t event);
    static void inCallback(uint8_t busid, uint8_t ep, uint32_t nbytes);
    static void outCallback(uint8_t busid, uint8_t ep, uint32_t nbytes);
};

// 默认串口对象，启用平台 UsbSerial 适配后可直接使用。
#if IS_ENA(PANTHER_USB_DEFAULT)
extern UsbSerial usbSerial;
#endif
