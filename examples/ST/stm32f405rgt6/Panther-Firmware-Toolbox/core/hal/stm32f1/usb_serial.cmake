include(${CMAKE_CURRENT_LIST_DIR}/../../../libs/usb_serial/usb_serial.cmake)

function(panther_stm32f1_usb_enable target)
    panther_usb_serial_enable(${target} PLATFORM stm32f1 ${ARGN})
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
endfunction()
