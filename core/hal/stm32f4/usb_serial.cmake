# 加载 USB Serial 库的 CMake 文件
include(${CMAKE_CURRENT_LIST_DIR}/../../../libs/usb_serial/usb_serial.cmake)
# 定义 STM32F4 USB Serial 函数，target 为目标名称
function(panther_stm32f4_usb_enable target)
    # 调用 USB Serial 库的启用函数，传入目标名称和平台名称
    panther_usb_serial_enable(${target} PLATFORM stm32f4)
    # 添加当前目录到目标的包含目录中
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
endfunction()
