/**
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：Serial 的 STM32H5 HAL 底层支持
 * 接收：单节点循环 GPDMA + 半满/全满/空闲事件；发送：普通 DMA 模式。
 */

/*
工程接入示例：
    // CubeMX 配置：UART 8 位无校验、DMA 字节传输、内存递增。
    // RX GPDMA 使用静态单节点循环链表（LinkedList Circular），节点由工程持续持有。
    // RX 节点配置：Linear、源固定/目标递增、两端字节宽度、两端突发长度 1。
    // 链表全执行，传输事件选择每个 Block；CubeMX 将循环队列链接到 uart->hdmarx。
    // TX GPDMA 使用 Normal，内存到外设、源递增/目标固定、两端字节宽度及突发长度 1。
    // 启用 UART、RX GPDMA 和 TX GPDMA IRQ，HAL 的句柄关联保持 CubeMX 默认生成。
    // IRQ 函数保留 CubeMX 生成的 HAL_UART_IRQHandler / HAL_DMA_IRQHandler 调用。
    // rx_dma_buf、tx_buf 及 DMA 链表节点放在 GPDMA 可访问的非缓存 SRAM。
    // 不要再手动清除 IDLE 或定义本库已经提供的三个 HAL 回调。

    // 定义串口缓冲区、DMA 缓冲区
    static uint8_t rx_buf[512];
    static uint8_t tx_buf[256];
    static uint8_t rx_dma_buf[128];
    // 定义串口对象
    Serial serial1({&huart1, rx_buf, sizeof(rx_buf), tx_buf, sizeof(tx_buf),
                    rx_dma_buf, sizeof(rx_dma_buf), HAL_GetTick});

    // UART/DMA 初始化完成之后调用，失败时检查句柄是否已被占用。
    serial1.begin();
    // 主循环调用，处理接收恢复和发送启动重试。
    serial1.service();

    // begin() 自动绑定，end() 停止成功后自动解绑；最多同时绑定 16 个串口，实际可用串口由芯片型号决定。
    // 需要支持 HAL_UARTEx_ReceiveToIdle_DMA 的 STM32H5 HAL 版本。
    // 本文件统一提供 RxEvent、TxCplt 和 Error 三个 HAL 回调；工程不能再重复定义。
    // USE_HAL_UART_REGISTER_CALLBACKS=1 时，保留 HAL 默认回调，不要另行注册覆盖。
*/

#include "../hal.h"
#include "../../../libs/serial/core/serial.h"

#if IS_ENA(HAL_STM32H5)

struct serial_binding_t {
    UART_HandleTypeDef* uart;
    Serial* serial;
};

static serial_binding_t serial_bindings[16];

static Serial* findSerial(UART_HandleTypeDef* uart) {
    for (size_t i = 0; i < sizeof(serial_bindings) / sizeof(serial_bindings[0]); ++i) {
        if (serial_bindings[i].uart == uart)
            return serial_bindings[i].serial;
    }
    return NULL;
}

/**
 * @brief 在临界区内绑定句柄，拒绝同一个句柄被不同对象同时占用。
 */
bool Serial::bindHardware() {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    Serial* owner = findSerial(uart);
    if (owner)
        return owner == this;
    for (size_t i = 0; i < sizeof(serial_bindings) / sizeof(serial_bindings[0]); ++i) {
        if (!serial_bindings[i].serial) {
            serial_bindings[i].uart = uart;
            serial_bindings[i].serial = this;
            return true;
        }
    }
    return false;
}

/**
 * @brief 只解除当前对象的绑定，不能移除其他串口对象。
 */
void Serial::unbindHardware() {
    for (size_t i = 0; i < sizeof(serial_bindings) / sizeof(serial_bindings[0]); ++i) {
        if (serial_bindings[i].serial == this) {
            serial_bindings[i].serial = NULL;
            serial_bindings[i].uart = NULL;
            return;
        }
    }
}

/**
 * @brief 启动 DMA 接收
 * @return 是否成功启动
 */
bool Serial::startReceive() {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    return HAL_UARTEx_ReceiveToIdle_DMA(uart, _cfg.rx_dma_buf,
                                       (uint16_t)_cfg.rx_dma_size) == HAL_OK;
}

/**
 * @brief 停止 DMA 接收
 * @return 是否成功停止
 */
bool Serial::stopReceive() {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    // 关闭 IDLE 中断
    __HAL_UART_DISABLE_IT(uart, UART_IT_IDLE);
    return HAL_UART_AbortReceive(uart) == HAL_OK;
}

/**
 * @brief 启动 DMA 发送
 * @return 是否成功启动
 */
bool Serial::startTransmit() {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    return HAL_UART_Transmit_DMA(uart, (uint8_t*)_tx_data, (uint16_t)_tx_size) == HAL_OK;
}

/**
 * @brief 停止 DMA 发送
 * @return 是否成功停止
 */
bool Serial::stopTransmit() {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    return HAL_UART_AbortTransmit(uart) == HAL_OK;
}

/**
 * @brief 查询接收 DMA 缓冲区剩余字节数
 * @return DMA 剩余未传输字节数
 */
size_t Serial::dmaRemaining() const {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    size_t remaining = __HAL_DMA_GET_COUNTER(uart->hdmarx);
    __DMB(); // GPDMA 计数单位是字节；屏障不替代缓存维护，缓冲使用非缓存 RAM
    return remaining;
}

/**
 * @brief 查询发送 DMA 是否已完成发送，包含移位寄存器
 * @return 是否空闲
 */
bool Serial::hardwareIdle() const {
    UART_HandleTypeDef* uart = (UART_HandleTypeDef*)_cfg.uart;
    return __HAL_UART_GET_FLAG(uart, UART_FLAG_TC) != RESET;
}

/**
 * @brief 进入临界区
 * @return 保存的中断状态
 */
uint32_t Serial::irqSave() const {
    uint32_t state = __get_PRIMASK();
    __disable_irq();
    __DMB();
    return state;
}

/**
 * @brief 退出临界区
 * @param state 保存的中断状态
 */
void Serial::irqRestore(uint32_t state) const {
    __DMB();
    __set_PRIMASK(state);
}

/**
 * @brief 判断当前是否可以等待
 * @return 当前环境是否允许等待
 */
bool Serial::canWait() const {
    return !__get_IPSR() && !__get_PRIMASK() && !__get_BASEPRI() && !__get_FAULTMASK();
}

// 接收 DMA 半满/全满/空闲事件统一转发。
extern "C" void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* uart, uint16_t size) {
    // size 是 HAL 记录的事件位置；公共层读取 DMA 当前计数，避免挂起事件重复搬运。
    (void)size;
    Serial* serial = findSerial(uart);
    if (serial)
        serial->onRxDmaEvent();
}

// 普通 TX DMA 最后由 UART TC 中断确认整段数据已从引脚发完。
extern "C" void HAL_UART_TxCpltCallback(UART_HandleTypeDef* uart) {
    Serial* serial = findSerial(uart);
    if (serial)
        serial->onTxComplete();
}

// HAL 的 DMA 错误可能中止双向传输，由前台统一恢复。
extern "C" void HAL_UART_ErrorCallback(UART_HandleTypeDef* uart) {
    Serial* serial = findSerial(uart);
    if (serial) {
        __HAL_UART_DISABLE_IT(uart, UART_IT_IDLE);
        serial->onError((uart->ErrorCode & HAL_UART_ERROR_DMA) != 0);
    }
}

#endif
