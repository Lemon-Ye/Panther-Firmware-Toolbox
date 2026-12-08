/** 
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：通用串口类
 * 特性：循环 DMA 接收、缓冲发送，支持多种硬件平台
 * 说明：串口类的实现依赖于底层 HAL，HAL 在 core/hal 下实现，由 core/hal/hal.h 选择芯片系列，串口类本身不依赖于芯片
 */


#pragma once

#include "../lwrb/lwrb.h"

class Serial {
    public:
        struct serial_hw_config_t {
            void*          uart;            // 串口句柄
            uint8_t*       rx_buf;          // 接收环形缓冲区
            size_t         rx_size;         // 实际容量为 rx_size - 1
            uint8_t*       tx_buf;          // 发送环形缓冲区
            size_t         tx_size;         // 实际容量为 tx_size - 1
            uint8_t*       rx_dma_buf;      // 接收 DMA 缓冲区
            size_t         rx_dma_size;     // 接收 DMA 缓冲区大小 偶数，范围 2～65534
            uint32_t       (*get_tick)();   // 毫秒计数函数，不能为空
        };

        explicit Serial(const serial_hw_config_t& config);
        ~Serial();
        Serial(const Serial&) = delete;
        Serial& operator=(const Serial&) = delete;

        // 前台使用：begin/end/service/flush；对象和缓冲必须保持有效，直到 DMA 停止。
        // DMA 接收事件需在半个缓冲接收周期内处理，避免硬件覆盖未搬运的数据。
        // 业务函数
        bool begin();                                  // 启动接收，重复调用保留数据
        void end();                                    // 停止收发；失败由 service() 重试
        int read();                                    // 读取一个字节，无数据返回 -1
        int peek() const;                              // 查看下一字节，不移除；无数据返回 -1
        size_t read(uint8_t* data, size_t size);        // 非阻塞读取，返回实际字节数
        size_t write(uint8_t data);                     // 发送一个字节
        size_t write(const uint8_t* data, size_t size); // 非阻塞入队，返回实际字节数
        size_t write(const char* text);                 // 发送字符串，不含结尾的 '\0'
        size_t print(const char* text);                 // 打印字符串
        size_t println(const char* text = "");          // 打印字符串并追加 \r\n
        size_t available() const;                       // 查询可读字节数
        size_t availableForWrite() const;               // 查询发送缓冲区剩余空间
        bool flush(uint32_t timeout = 1000);            // 等待发送完成；默认超时 1000 ms，返回是否成功
        void clearRx();                                 // 清空接收缓冲区
        size_t rxDropped() const;                       // 仅统计软件接收缓冲溢出
        uint32_t errorCount() const;                    // 硬件错误/启动失败次数
        // 主循环调用函数
        void service();                                 // 错误恢复、发送重试及停止重试
        // 硬件事件入口，由底层自动转发 
        void onRxDmaEvent();                           // 底层转发 DMA 半满/全满/空闲事件
        void onTxComplete();                           // 底层转发整段发送完成事件
        void onError(bool tx_error = false);            // 标记接收错误及发送 DMA 错误

    private:
        serial_hw_config_t _cfg;
        lwrb_t _rx;
        lwrb_t _tx;
        bool _initialized;  // 是否已初始化 
        bool _stopping;     // 停止失败时，service() 继续停止
        bool _tx_error;     // 当前发送段出错，等待前台停止 DMA
        bool _rx_active;    // 是否正在接收
        bool _tx_busy;      // 是否正在发送
        bool _rx_restart;  // 错误后在 service() 中停止并重启 DMA
        size_t _rx_dma_pos; // 上次已转入环形缓冲的 DMA 位置
        const uint8_t* _tx_data; 
        size_t _tx_size;
        size_t _rx_dropped;     // 接收缓冲区满而丢弃的新字节数
        uint32_t _error_count;  // 硬件错误/启动失败次数
        
        // 通用逻辑，由临界区保护
        void startTx();
        void finishTx();
        void receiveDma();
        void receiveData(const uint8_t* data, size_t size);
        uint32_t getTick() const;

        // 以下底层函数由 core/hal 下所选芯片系列实现，通用串口类不依赖 SDK。
        bool bindHardware();                           // begin() 时绑定硬件句柄与当前对象
        void unbindHardware();                         // 停止后解除绑定，均在临界区内调用
        bool startReceive();                           // 从 rx_dma_buf[0] 开始循环 DMA 接收
        bool stopReceive();                            // 停止 DMA，返回时确保不再写入缓冲
        bool startTransmit();                          // 异步发送 _tx_data，共 _tx_size 字节
        bool stopTransmit();                           // 停止发送，返回时确保不再读取缓冲
        size_t dmaRemaining() const;                   // DMA 剩余字节数，并保证内存可见性
        bool hardwareIdle() const;                     // 硬件是否已完成物理发送
        uint32_t irqSave() const;                      // 保存中断状态并进入临界区
        void irqRestore(uint32_t state) const;         // 恢复原中断状态，必须支持嵌套
        bool canWait() const;                          // 是否为允许等待的前台环境
};
