#include "usb_serial.h"
#include <limits.h>
#include <string.h>

// EP0 线程可以和中断/前台同时操作控制器；本实现选用纯中断设备模式。
#ifdef CONFIG_USBDEV_EP0_THREAD
#error "UsbSerial requires CONFIG_USBDEV_EP0_THREAD disabled"
#endif

/**
 * @brief USB 总线与串口对象的绑定表，每条总线最多绑定一个对象
 */
UsbSerial* UsbSerial::owners_[CONFIG_USBDEV_MAX_BUS] = {};

/**
 * @brief 保存中断状态并进入临界区
 * @param serial 提供中断保护函数的串口对象
 */
UsbSerial::Guard::Guard(const UsbSerial& serial)
    : serial_(serial), state_(serial.cfg_.irq_save && serial.cfg_.irq_restore ? serial.cfg_.irq_save() : 0) {}

/**
 * @brief 离开临界区并恢复进入前的中断状态，支持嵌套调用
 */
UsbSerial::Guard::~Guard() {
    if (serial_.cfg_.irq_save && serial_.cfg_.irq_restore)
        serial_.cfg_.irq_restore(state_);
}

/**
 * @brief 构造函数，仅保存配置，不初始化 USB 硬件
 * @param config USB 总线、描述符、缓冲区及临界区配置
 */
UsbSerial::UsbSerial(const usb_config_t& config) : cfg_(config) {}

/**
 * @brief 析构函数，停止 USB 控制器并解除总线绑定
 */
UsbSerial::~UsbSerial() { end(); }

/**
 * @brief 检查总线、端点、缓冲区大小、重叠关系及 USB 缓冲区对齐
 * @return 配置有效返回 true；DMA 可访问性和 cache 属性仍由工程保证
 */
bool UsbSerial::validConfig() const {
    if (cfg_.busid >= CONFIG_USBDEV_MAX_BUS || !cfg_.reg_base || !cfg_.descriptor ||
        !cfg_.descriptor->device_descriptor_callback || !cfg_.descriptor->config_descriptor_callback ||
        !cfg_.irq_save || !cfg_.irq_restore ||
        (cfg_.in_ep & 0xF0) != 0x80 || !(cfg_.in_ep & 0x0F) ||
        (cfg_.out_ep & 0xF0) != 0 || !cfg_.out_ep ||
        cfg_.rx_size < 2 || cfg_.tx_size < 2 ||
        cfg_.rx_size > ULONG_MAX || cfg_.tx_size > ULONG_MAX || cfg_.usb_buf_size < 64)
        return false;
    const uint8_t* buffers[] = {cfg_.rx_buf, cfg_.tx_buf, cfg_.rx_usb_buf, cfg_.tx_usb_buf};
    const size_t sizes[] = {cfg_.rx_size, cfg_.tx_size, cfg_.usb_buf_size, cfg_.usb_buf_size};
    for (size_t i = 0; i < ARRAY_CNT(buffers); ++i) {
        if (!buffers[i]) return false;
        for (size_t j = 0; j < i; ++j) {
            uintptr_t a = reinterpret_cast<uintptr_t>(buffers[i]);
            uintptr_t b = reinterpret_cast<uintptr_t>(buffers[j]);
            if (a <= b ? b - a < sizes[i] : a - b < sizes[j]) return false;
        }
    }
    return reinterpret_cast<uintptr_t>(cfg_.rx_usb_buf) % CONFIG_USB_ALIGN_SIZE == 0 &&
           reinterpret_cast<uintptr_t>(cfg_.tx_usb_buf) % CONFIG_USB_ALIGN_SIZE == 0;
}

/**
 * @brief 注册 CDC 接口及端点，绑定总线并初始化 USB 控制器
 * @return 初始化成功返回 true，不代表主机已经完成枚举
 */
bool UsbSerial::begin() {
    if (!validConfig()) return false;
    {
        Guard guard(*this);
        if (initialized_) return true;
        if (owners_[cfg_.busid]) return false;
        owners_[cfg_.busid] = this;
        lwrb_init(&rx_, cfg_.rx_buf, cfg_.rx_size);
        lwrb_init(&tx_, cfg_.tx_buf, cfg_.tx_size);
        rx_dropped_ = 0;
        errors_ = 0;
        resetTransfers();
        initialized_ = true;
    }
    // 初始化/反初始化可能操作时钟及等待硬件，不能放在关中断区间。
    usbd_desc_register(cfg_.busid, cfg_.descriptor);
    ARRAY_ZERO(interfaces_);
    usbd_add_interface(cfg_.busid, usbd_cdc_acm_init_intf(cfg_.busid, &interfaces_[0]));
    usbd_add_interface(cfg_.busid, usbd_cdc_acm_init_intf(cfg_.busid, &interfaces_[1]));
    in_.ep_addr = cfg_.in_ep;
    in_.ep_cb = inCallback;
    out_.ep_addr = cfg_.out_ep;
    out_.ep_cb = outCallback;
    usbd_add_endpoint(cfg_.busid, &in_);
    usbd_add_endpoint(cfg_.busid, &out_);
    if (usbd_initialize(cfg_.busid, cfg_.reg_base, eventCallback) != 0) {
        end();
        Guard guard(*this);
        ++errors_;
        return false;
    }
    return true;
}

/**
 * @brief 停止 USB 控制器，解除总线绑定并清空收发缓冲区
 */
void UsbSerial::end() {
    if (!initialized_) return;
    {
        Guard guard(*this);
        configured_ = false;
    }
    // 板级 deinit 必须禁用 USB IRQ、停止控制器，返回后不能再访问缓冲区。
    usbd_deinitialize(cfg_.busid);
    Guard guard(*this);
    owners_[cfg_.busid] = nullptr;
    initialized_ = false;
    resetTransfers();
}

/**
 * @brief 重置连接及在途传输状态，丢弃当前会话的收发数据
 */
void UsbSerial::resetTransfers() {
    configured_ = suspended_ = rx_busy_ = fault_ = false;
    tx_state_ = TxState::Idle;
    tx_count_ = 0;
    in_mps_ = out_mps_ = 0;
    lwrb_reset(&rx_);
    lwrb_reset(&tx_);
}

/**
 * @brief 判断 USB 是否已配置、未挂起且无传输故障
 * @return 可以提交数据时返回 true；不检查主机 DTR 状态
 */
bool UsbSerial::ready() const {
    // SET_CONFIGURATION(0) 在 CherryUSB 中没有对应 event，需同时查询 core 状态。
    return initialized_ && configured_ && !suspended_ && !fault_ &&
           usb_device_is_configured(cfg_.busid);
}

/**
 * @brief 查询 USB 当前是否可以收发数据
 * @return 已配置、未挂起且无故障返回 true，不代表主机应用已打开串口
 */
bool UsbSerial::connected() const { Guard g(*this); return ready(); }

/**
 * @brief 提交一个最大包长度的异步 OUT 接收
 */
void UsbSerial::receive() {
    if (!ready() || rx_busy_) return;
    rx_busy_ = true;
    if (usbd_ep_start_read(cfg_.busid, cfg_.out_ep, cfg_.rx_usb_buf, out_mps_) != 0) {
        rx_busy_ = false;
        ++errors_;
    }
}

/**
 * @brief 从发送环形缓冲区复制数据并提交异步 IN 传输，或补发零长度包
 */
void UsbSerial::transmit() {
    if (!ready()) return;
    if (tx_state_ == TxState::ZlpPending) {
        tx_state_ = TxState::Zlp;
        if (usbd_ep_start_write(cfg_.busid, cfg_.in_ep, nullptr, 0) != 0) {
            tx_state_ = TxState::ZlpPending;
            ++errors_;
        }
    } else if (tx_state_ == TxState::Idle) {
        tx_count_ = lwrb_peek(&tx_, 0, cfg_.tx_usb_buf, in_mps_);
        if (!tx_count_) return;
        tx_state_ = TxState::Data;
        if (usbd_ep_start_write(cfg_.busid, cfg_.in_ep, cfg_.tx_usb_buf,
                                static_cast<uint32_t>(tx_count_)) != 0) {
            tx_state_ = TxState::Idle;
            ++errors_;
        }
    }
}

/**
 * @brief 主循环或通信任务调用，提交发送并重试失败的收发启动
 */
void UsbSerial::service() {
    Guard guard(*this);
    receive();
    transmit();
}

/**
 * @brief CherryUSB 总线事件入口，维护枚举、复位、挂起及断连状态
 * @param busid USB 总线编号
 * @param event CherryUSB 事件类型
 */
void UsbSerial::eventCallback(uint8_t busid, uint8_t event) {
    if (busid >= CONFIG_USBDEV_MAX_BUS || !owners_[busid]) return;
    UsbSerial& s = *owners_[busid];
    Guard guard(s);
    switch (event) {
    case USBD_EVENT_RESET:
    case USBD_EVENT_DISCONNECTED:
    case USBD_EVENT_DEINIT:
        s.resetTransfers(); // 取消的旧会话数据不发送到下一次连接
        break;
    case USBD_EVENT_CONFIGURED:
        s.resetTransfers(); // 重复 SET_CONFIGURATION 也会重建端点，旧传输不再有效
        s.in_mps_ = usbd_get_ep_mps(busid, s.cfg_.in_ep);
        s.out_mps_ = usbd_get_ep_mps(busid, s.cfg_.out_ep);
        s.configured_ = true;
        if (!s.in_mps_ || !s.out_mps_ || s.in_mps_ > s.cfg_.usb_buf_size ||
            s.out_mps_ > s.cfg_.usb_buf_size) {
            s.fault_ = true;
            ++s.errors_;
        }
        s.receive();
        break;
    case USBD_EVENT_SUSPEND: s.suspended_ = true; break;
    case USBD_EVENT_RESUME: s.suspended_ = false; break;
    case USBD_EVENT_ERROR: ++s.errors_; break;
    default: break;
    }
}

/**
 * @brief OUT 端点接收完成，将数据搬入接收环形缓冲区并继续接收
 * @param busid USB 总线编号
 * @param ep 接收端点地址，包含方向位
 * @param nbytes 本次实际接收字节数
 */
void UsbSerial::outCallback(uint8_t busid, uint8_t ep, uint32_t nbytes) {
    if (busid >= CONFIG_USBDEV_MAX_BUS || !owners_[busid]) return;
    UsbSerial& s = *owners_[busid];
    Guard guard(s);
    if (!s.configured_ || ep != s.cfg_.out_ep || !s.rx_busy_) return;
    s.rx_busy_ = false;
    if (nbytes > s.out_mps_) {
        ++s.errors_;
        s.fault_ = true;
        return;
    }
    s.rx_dropped_ += nbytes - lwrb_write(&s.rx_, s.cfg_.rx_usb_buf, nbytes);
    s.receive();
}

/**
 * @brief IN 端点发送完成，释放已发送数据并更新零长度包状态
 * @param busid USB 总线编号
 * @param ep 发送端点地址，包含方向位
 * @param nbytes 本次实际发送字节数
 */
void UsbSerial::inCallback(uint8_t busid, uint8_t ep, uint32_t nbytes) {
    if (busid >= CONFIG_USBDEV_MAX_BUS || !owners_[busid]) return;
    UsbSerial& s = *owners_[busid];
    Guard guard(s);
    if (!s.configured_ || ep != s.cfg_.in_ep) return;
    if (s.tx_state_ == TxState::Data && nbytes == s.tx_count_) {
        lwrb_skip(&s.tx_, s.tx_count_);
        s.tx_state_ = nbytes == s.in_mps_ ? TxState::ZlpPending : TxState::Idle;
    } else if (s.tx_state_ == TxState::Zlp && nbytes == 0) {
        s.tx_state_ = TxState::Idle;
    } else {
        ++s.errors_;
        s.fault_ = true; // 异常完成不能擅自重发，以免重复；等待 reset/end
    }
    // 下一次提交由 service 执行，避免在完成回调里连续占用 CPU。
}

/**
 * @brief 从接收环形缓冲区读取数据，不等待新数据
 * @param data 接收数据缓冲区
 * @param size 最多读取的字节数
 * @return 实际读取的字节数
 */
size_t UsbSerial::read(uint8_t* data, size_t size) {
    Guard g(*this);
    return initialized_ && data ? lwrb_read(&rx_, data, size) : 0;
}

/**
 * @brief 读取接收环形缓冲区的一个字节
 * @return 读取到的字节，无数据返回 -1
 */
int UsbSerial::read() { uint8_t b; return read(&b, 1) == 1 ? b : -1; }

/**
 * @brief 查看接收环形缓冲区的下一个字节，不移除
 * @return 下一个字节，无数据返回 -1
 */
int UsbSerial::peek() const {
    Guard g(*this);
    uint8_t b;
    return initialized_ && lwrb_peek(&rx_, 0, &b, 1) == 1 ? b : -1;
}

/**
 * @brief 写入数据到发送环形缓冲区，由 service() 提交 USB 发送
 * @param data 待发送数据
 * @param size 待发送字节数
 * @return 实际入队的字节数；未连接或缓冲区满时返回 0
 */
size_t UsbSerial::write(const uint8_t* data, size_t size) {
    Guard g(*this);
    return ready() && data ? lwrb_write(&tx_, data, size) : 0;
}

/**
 * @brief 写入一个字节到发送环形缓冲区
 * @param data 待发送字节
 * @return 实际入队的字节数
 */
size_t UsbSerial::write(uint8_t data) { return write(&data, 1); }

/**
 * @brief 写入字符串到发送环形缓冲区，不含结尾的空字符
 * @param text 待发送字符串
 * @return 实际入队的字节数
 */
size_t UsbSerial::write(const char* text) {
    return text ? write(reinterpret_cast<const uint8_t*>(text), strlen(text)) : 0;
}

/**
 * @brief 打印字符串到发送环形缓冲区
 * @param text 待打印字符串
 * @return 实际入队的字节数
 */
size_t UsbSerial::print(const char* text) { return write(text); }

/**
 * @brief 打印字符串并追加回车换行到发送环形缓冲区
 * @param text 待打印字符串
 * @return 正文和回车换行实际入队的字节总数，空间不足时可能部分入队
 */
size_t UsbSerial::println(const char* text) {
    // 外层临界区防止不同任务的文本与换行互相穿插；仍允许空间不足时部分入队。
    Guard g(*this);
    size_t n = write(text);
    return n + write("\r\n");
}

/**
 * @brief 查询接收环形缓冲区可读字节数
 * @return 可读字节数
 */
size_t UsbSerial::available() const {
    Guard g(*this); return initialized_ ? lwrb_get_full(&rx_) : 0;
}

/**
 * @brief 查询发送环形缓冲区剩余空间
 * @return 可以非阻塞入队的字节数，未连接时返回 0
 */
size_t UsbSerial::availableForWrite() const {
    Guard g(*this); return ready() ? lwrb_get_free(&tx_) : 0;
}

/**
 * @brief 查询发送队列和当前 USB 传输是否均为空闲
 * @return 没有排队数据、在途数据或待发零长度包时返回 true
 */
bool UsbSerial::txIdle() const {
    Guard g(*this); return tx_state_ == TxState::Idle && (!initialized_ || !lwrb_get_full(&tx_));
}

/**
 * @brief 清空软件接收缓冲区，不取消当前 USB 接收
 */
void UsbSerial::clearRx() { Guard g(*this); if (initialized_) lwrb_reset(&rx_); }

/**
 * @brief 查询接收环形缓冲区溢出导致的丢弃字节数
 * @return 自最近一次成功开始初始化流程以来累计丢弃的字节数
 */
size_t UsbSerial::rxDropped() const { Guard g(*this); return rx_dropped_; }

/**
 * @brief 查询初始化、端点提交失败及异常完成次数
 * @return 本次初始化流程累计的错误次数
 */
uint32_t UsbSerial::errorCount() const { Guard g(*this); return errors_; }
