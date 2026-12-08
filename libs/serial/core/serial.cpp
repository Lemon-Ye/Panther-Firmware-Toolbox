#include "serial.h"
#include <limits.h>

static bool buffersOverlap(const uint8_t* a, size_t a_size,
                           const uint8_t* b, size_t b_size) {
    uintptr_t a_addr = (uintptr_t)a;
    uintptr_t b_addr = (uintptr_t)b;
    return a_addr <= b_addr ? b_addr - a_addr < a_size : a_addr - b_addr < b_size;
}

/**
 * @brief 构造函数
 * @param config 硬件配置
 */
Serial::Serial(const serial_hw_config_t& config)
    : _cfg(config), _rx{}, _tx{}, _initialized(false), _stopping(false), _tx_error(false),
      _rx_active(false), _tx_busy(false), _rx_restart(false), _rx_dma_pos(0), _tx_data(NULL), _tx_size(0),
      _rx_dropped(0), _error_count(0) {
}

/**
 * @brief 析构函数
 */
Serial::~Serial() {
    end();
    // 即使硬件停止失败，也不能让底层回调保存已销毁对象的地址。
    uint32_t irq_state = irqSave();
    unbindHardware();
    irqRestore(irq_state);
}

/**
 * @brief 启动接收
 * @return 是否成功启动
 */
bool Serial::begin() {
    // 仅前台初始化，避免底层启动/停止 DMA 时无法推进毫秒时基。
    if (!canWait())
        return false;
    // 禁用中断保护初始化过程
    uint32_t irq_state = irqSave();
    if (_initialized) {
        irqRestore(irq_state);
        return !_stopping;
    }
    // 检查配置参数
    if (!_cfg.uart || !_cfg.get_tick || !_cfg.rx_buf || !_cfg.tx_buf || !_cfg.rx_dma_buf ||
        _cfg.rx_size < 2 || _cfg.tx_size < 2 ||
        _cfg.rx_size > ULONG_MAX || _cfg.tx_size > ULONG_MAX ||
        _cfg.rx_dma_size < 2 || _cfg.rx_dma_size > 65534 || (_cfg.rx_dma_size & 1)) {
        irqRestore(irq_state);
        return false;
    }
    // 获取缓冲区地址，确保三块缓冲区互不重叠
    if (buffersOverlap(_cfg.rx_buf, _cfg.rx_size, _cfg.tx_buf, _cfg.tx_size) ||
        buffersOverlap(_cfg.rx_buf, _cfg.rx_size, _cfg.rx_dma_buf, _cfg.rx_dma_size) ||
        buffersOverlap(_cfg.tx_buf, _cfg.tx_size, _cfg.rx_dma_buf, _cfg.rx_dma_size)) {
        irqRestore(irq_state);
        return false;
    }
    // 自动绑定硬件与对象，避免手动为每个串口编写 HAL 回调转发。
    if (!bindHardware()) {
        ++_error_count;
        irqRestore(irq_state);
        return false;
    }
    // 初始化环形缓冲区
    lwrb_init(&_rx, _cfg.rx_buf, _cfg.rx_size);
    lwrb_init(&_tx, _cfg.tx_buf, _cfg.tx_size);
    // 重置统计数据
    _rx_dropped = 0;
    _error_count = 0;
    _rx_restart = false;
    _tx_error = false;
    _rx_dma_pos = 0;
    // 设置初始化标志
    _initialized = true;
    // 启动 DMA 接收，并检查是否成功；失败时底层必须不再访问 DMA 缓冲。
    _rx_active = startReceive();
    if (!_rx_active) {
        ++_error_count;
        _initialized = false;
        unbindHardware(); // 启动失败，释放句柄，允许之后重试
        irqRestore(irq_state);
        return false;
    }
    irqRestore(irq_state);
    return true;
}

/**
 * @brief 停止收发并丢弃待发送数据
 */
void Serial::end() {
    if (!canWait())
        return;
    uint32_t irq_state = irqSave();
    if (!_initialized) {
        irqRestore(irq_state);
        return;
    }
    _stopping = true;
    _rx_active = false;
    irqRestore(irq_state);

    // HAL 停止 DMA 可能等待硬件，必须在开中断环境执行。
    bool rx_stopped = stopReceive();
    bool tx_stopped = stopTransmit();
    irq_state = irqSave();
    if (!rx_stopped || !tx_stopped) {
        ++_error_count;
        irqRestore(irq_state);
        return;
    }
    unbindHardware();
    _initialized = false;
    _stopping = false;
    _rx_restart = false;
    _tx_error = false;
    _tx_busy = false;
    _tx_size = 0;
    _tx_data = NULL;
    lwrb_reset(&_rx);
    lwrb_reset(&_tx);
    irqRestore(irq_state);
}

/**
 * @brief 读取环形缓冲区数据
 * @param pData 接收数据缓冲区
 * @param Size 最多读取的字节数
 * @return 实际读取的字节数
 */
size_t Serial::read(uint8_t* pData, size_t Size) {
    uint32_t irq_state = irqSave();
    size_t count = 0;
    if (_initialized && !_stopping && pData && Size)
        count = lwrb_read(&_rx, pData, Size);
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 读取一个字节的环形缓冲区数据
 * @return 读取的字节，无数据返回 -1
 */
int Serial::read() {
    uint8_t data;
    return read(&data, 1) == 1 ? data : -1;
}

/**
 * @brief 查看环形缓冲区下一个字节，不移除
 * @return 下一个字节，无数据返回 -1
 */
int Serial::peek() const {
    uint32_t irq_state = irqSave();
    uint8_t data;
    int result = -1;
    if (_initialized && !_stopping && lwrb_peek(&_rx, 0, &data, 1) == 1)
        result = data;
    irqRestore(irq_state);
    return result;
}

/**
 * @brief 写入数据到发送环形缓冲区
 * @param pData 待发送数据
 * @param Size 待发送字节数
 * @return 实际入队的字节数
 */
size_t Serial::write(const uint8_t* pData, size_t Size) {
    uint32_t irq_state = irqSave();
    size_t count = 0;
    if (_initialized && !_stopping && pData && Size) {
        count = lwrb_write(&_tx, pData, Size);
        startTx();
    }
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 写入一个字节到发送环形缓冲区
 * @param data 待发送字节
 * @return 实际入队的字节数
 */
size_t Serial::write(uint8_t data) {
    return write(&data, 1);
}

/**
 * @brief 写入字符串到发送环形缓冲区
 * @param text 待发送字符串
 * @return 实际入队的字节数
 */
size_t Serial::write(const char* text) {
    return text ? write((const uint8_t*)text, strlen(text)) : 0;
}

/**
 * @brief 打印字符串到发送环形缓冲区
 * @param text 待打印字符串
 * @return 实际入队的字节数
 */
size_t Serial::print(const char* text) {
    return write(text);
}

/**
 * @brief 打印字符串并换行到发送环形缓冲区
 * @param text 待打印字符串
 * @return 实际入队的字节数
 */
size_t Serial::println(const char* text) {
    if (!text)
        return 0;
    uint32_t irq_state = irqSave();
    size_t length = strlen(text);
    size_t count = write((const uint8_t*)text, length);
    // 正文未全部入队时，不插入换行；调用者根据返回值处理剩余数据。
    if (count == length)
        count += write("\r\n");
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 查询环形缓冲区可读字节数
 * @return 可读字节数
 */
size_t Serial::available() const {
    uint32_t irq_state = irqSave();
    size_t count = _initialized && !_stopping ? lwrb_get_full(&_rx) : 0;
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 查询环形缓冲区可写字节数
 * @return 发送缓冲区剩余空间
 */
size_t Serial::availableForWrite() const {
    uint32_t irq_state = irqSave();
    size_t count = _initialized && !_stopping ? lwrb_get_free(&_tx) : 0;
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 清空接收缓冲区
 */
void Serial::clearRx() {
    uint32_t irq_state = irqSave();
    if (_initialized) {
        if (_rx_active) {
            // 丢弃 DMA 中尚未转入环形缓冲的旧数据，后续新数据正常接收。
            size_t remaining = dmaRemaining();
            if (remaining <= _cfg.rx_dma_size)
                _rx_dma_pos = (_cfg.rx_dma_size - remaining) % _cfg.rx_dma_size;
        }
        lwrb_reset(&_rx);
    }
    irqRestore(irq_state);
}

/**
 * @brief 查询接收缓冲区丢弃的字节数
 * @return 接收缓冲区满而丢弃的新字节数
 */
size_t Serial::rxDropped() const {
    uint32_t irq_state = irqSave();
    size_t count = _rx_dropped;
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 查询错误计数
 * @return 硬件错误及启动失败次数
 */
uint32_t Serial::errorCount() const {
    uint32_t irq_state = irqSave();
    uint32_t count = _error_count;
    irqRestore(irq_state);
    return count;
}

/**
 * @brief 主循环调用
 */
void Serial::service() {
    // 停止 DMA 放在临界区外，避免 HAL 超时等待时中断无法推进时基。
    if (!canWait())
        return;

    uint32_t irq_state = irqSave();
    bool stopping = _initialized && _stopping;
    bool rx_restart = _initialized && _rx_restart;
    bool tx_error = _initialized && _tx_error;
    irqRestore(irq_state);
    if (stopping) {
        end();
        return;
    }

    bool tx_stopped = !tx_error || stopTransmit();
    bool rx_stopped = !rx_restart || stopReceive();
    irq_state = irqSave();
    if (_initialized && !_stopping) {
        if (tx_error) {
            if (tx_stopped) {
                // 进度不确定的失败段不自动重发，避免重复发送前缀。
                lwrb_skip(&_tx, _tx_size);
                _tx_size = 0;
                _tx_data = NULL;
                _tx_busy = false;
                _tx_error = false;
            } else {
                ++_error_count;
            }
        }
        if (rx_restart) {
            if (rx_stopped) {
                _rx_dma_pos = 0;
                _rx_active = startReceive();
                _rx_restart = !_rx_active;
                if (!_rx_active)
                    ++_error_count;
            } else {
                ++_error_count;
            }
        }
        startTx();
    }
    irqRestore(irq_state);
}

/**
 * @brief 获取毫秒时基
 * @return 毫秒计数
 */
uint32_t Serial::getTick() const {
    return _cfg.get_tick();
}

/**
 * @brief 等待发送完成
 * @param Timeout 超时时间，单位 ms；0 表示立即检查
 * @return 是否成功等待发送完成
 */
bool Serial::flush(uint32_t Timeout) {
    // 等待依赖 UART IRQ 和毫秒时基，不允许从中断或关中断区域调用。
    if (!canWait())
        return false;
    uint32_t irq_state = irqSave();
    bool ready = _initialized && !_stopping && !_tx_error;
    uint32_t errors = _error_count;
    irqRestore(irq_state);
    if (!ready)
        return false;

    uint32_t start = getTick();
    while (1) {
        service();
        irq_state = irqSave();
        ready = _initialized && !_stopping && !_tx_error && _error_count == errors;
        bool finished = ready && !_tx_busy && !lwrb_get_full(&_tx) && hardwareIdle();
        irqRestore(irq_state);
        if (!ready)
            return false;
        if (finished)
            return true;
        if (!Timeout || (uint32_t)(getTick() - start) >= Timeout)
            return false;
    }
}

/**
 * @brief 接收数据到环形缓冲区
 * @param data 接收数据
 * @param size 接收字节数
 */
void Serial::receiveData(const uint8_t* data, size_t size) {
    size_t count = lwrb_write(&_rx, data, size);
    _rx_dropped += size - count;
}

/**
 * @brief 处理 DMA 接收数据
 */
void Serial::receiveDma() {
    // DMA HT/TC/IDLE 事件共用同一写入位置，不使用事件自带的旧位置。
    // 避免 IDLE 和 HT/TC 同时挂起时，旧事件造成重复复制。
    if (!_initialized || _stopping || !_rx_active)
        return;
    // 获取 DMA 剩余未传输字节数
    size_t remaining = dmaRemaining();
    if (remaining > _cfg.rx_dma_size) {
        ++_error_count;
        _rx_active = false;
        _rx_restart = true;
        return;
    }
    // 计算 DMA 缓冲区写入位置
    size_t pos = (_cfg.rx_dma_size - remaining) % _cfg.rx_dma_size;
    if (pos > _rx_dma_pos) {
        receiveData(&_cfg.rx_dma_buf[_rx_dma_pos], pos - _rx_dma_pos);
    } else if (pos < _rx_dma_pos) {
        receiveData(&_cfg.rx_dma_buf[_rx_dma_pos], _cfg.rx_dma_size - _rx_dma_pos);
        if (pos)
            receiveData(_cfg.rx_dma_buf, pos);
    }
    _rx_dma_pos = pos;
}

/**
 * @brief 发送缓冲区找到下一段连续数据并启动发送
 */
void Serial::startTx() {
    if (_tx_busy || _tx_error || _stopping)
        return;
    // 获取环形缓冲区连续可读数据长度
    _tx_size = lwrb_get_linear_block_read_length(&_tx);
    if (!_tx_size)
        return;
    if (_tx_size > UINT16_MAX)
        _tx_size = UINT16_MAX;
    // 获取环形缓冲区连续可读数据地址
    _tx_data = (const uint8_t*)lwrb_get_linear_block_read_address(&_tx);
    _tx_busy = true;
    if (!startTransmit()) {
        _tx_busy = false; // 未启动的字节留在队列，service() 可重试
        _tx_size = 0;
        ++_error_count;
    }
}

/**
 * @brief 当前整段数据发送完后释放缓冲区并续传下一段
 */
void Serial::finishTx() {
    // 硬件发送完之前保留原数据，避免覆盖。
    if (!_tx_busy)
        return;
    lwrb_skip(&_tx, _tx_size);
    _tx_busy = false;
    _tx_size = 0;
    startTx();
}

/**
 * @brief DMA 半满/全满/空闲事件后调用
 */
void Serial::onRxDmaEvent() {
    uint32_t irq_state = irqSave();
    receiveDma();
    irqRestore(irq_state);
}

/**
 * @brief 当前整段数据发送完后调用一次
 */
void Serial::onTxComplete() {
    uint32_t irq_state = irqSave();
    if (_initialized && !_stopping && !_tx_error)
        finishTx();
    irqRestore(irq_state);
}

/**
 * @brief 记录错误，前台停止 DMA 后再恢复
 * @param tx_error 是否同时发生影响发送的 DMA 错误
 */
void Serial::onError(bool tx_error) {
    uint32_t irq_state = irqSave();
    if (_initialized && !_stopping) {
        ++_error_count;
        _rx_active = false;
        _rx_restart = true;
        if (tx_error && _tx_busy)
            _tx_error = true;
    }
    irqRestore(irq_state);
}
