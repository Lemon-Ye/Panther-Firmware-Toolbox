# USB 模块构建入口
function(panther_usb_serial_enable target)
    # 
    cmake_parse_arguments(
        USB    
        ""
        "PLATFORM;DCD;CUBEMX_USB_SOURCE;CUBEMX_IRQ_SOURCE"
        "PORT_SOURCES;PORT_INCLUDE_DIRS"
        ${ARGN}
    )
    if(USB_UNPARSED_ARGUMENTS OR NOT TARGET ${target})
        message(
            FATAL_ERROR
            "panther_usb_serial_enable: invalid arguments or target"
        )
    endif()
    get_target_property(
        enabled
        ${target}
        PANTHER_USB_SERIAL_ENABLED
    )
    if(enabled)
        message(
            FATAL_ERROR
            "UsbSerial is already enabled for ${target}"
        )
    endif()
    get_filename_component(
        toolbox
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../.."
        ABSOLUTE
    )
    set(
        cherry
        "${toolbox}/libs/usb_serial/cherryusb"
    )

    if(USB_PLATFORM STREQUAL "stm32f4" OR USB_PLATFORM STREQUAL "stm32f1")
        if(USB_DCD OR USB_PORT_SOURCES OR USB_PORT_INCLUDE_DIRS)
            message(
                FATAL_ERROR
                "${USB_PLATFORM} uses its built-in USB port; use PLATFORM custom for overrides"
            )
        endif()
        # 仅替换 CubeMX 两个源文件的 HAL 调用，HAL 驱动保持原样编译。
        get_target_property(
            firmware_dir
            ${target}
            SOURCE_DIR
        )
        if(USB_PLATFORM STREQUAL "stm32f1")
            set(usb_source_name usb)
            set(usb_dcd fsdev)
            target_compile_definitions(${target} PRIVATE PANTHER_USB_BUILD_STM32F1=1)
        else()
            target_compile_definitions(${target} PRIVATE PANTHER_USB_BUILD_STM32F4=1)
            set(usb_source_name usb_otg)
            set(usb_dcd dwc2)
        endif()
        if(NOT USB_CUBEMX_USB_SOURCE)
            set(
                USB_CUBEMX_USB_SOURCE
                "${firmware_dir}/Core/Src/${usb_source_name}.c"
            )
        endif()
        if(NOT USB_CUBEMX_IRQ_SOURCE)
            set(
                USB_CUBEMX_IRQ_SOURCE
                "${firmware_dir}/Core/Src/${USB_PLATFORM}xx_it.c"
            )
        endif()
        foreach(
            source
            IN
            ITEMS
            USB_CUBEMX_USB_SOURCE
            USB_CUBEMX_IRQ_SOURCE
        )
            get_filename_component(
                ${source}
                "${${source}}"
                ABSOLUTE
                BASE_DIR
                "${firmware_dir}"
            )
            if(NOT EXISTS "${${source}}")
                message(
                    FATAL_ERROR
                    "UsbSerial: missing ${source}: ${${source}}"
                )
            endif()
        endforeach()
        set_property(
            SOURCE
            "${USB_CUBEMX_USB_SOURCE}"
            TARGET_DIRECTORY
            ${target}
            APPEND
            PROPERTY
            COMPILE_DEFINITIONS
            HAL_PCD_Init=pantherUsbSerialPcdInit
        )
        set_property(
            SOURCE
            "${USB_CUBEMX_IRQ_SOURCE}"
            TARGET_DIRECTORY
            ${target}
            APPEND
            PROPERTY
            COMPILE_DEFINITIONS
            HAL_PCD_IRQHandler=pantherUsbSerialPcdIrq
        )
        set(
            USB_DCD
            ${usb_dcd}
        )
        set(
            USB_PORT_SOURCES
            "${toolbox}/core/hal/${USB_PLATFORM}/usb_serial_port.c"
        )
    elseif(USB_PLATFORM STREQUAL "custom")
        if(NOT USB_DCD OR NOT USB_PORT_SOURCES)
            message(
                FATAL_ERROR
                "custom requires DCD dwc2|fsdev and PORT_SOURCES"
            )
        endif()
    else()
        message(
            FATAL_ERROR
            "No built-in UsbSerial port for '${USB_PLATFORM}'. Use stm32f1, stm32f4, or custom with a verified MCU port."
        )
    endif()
    if(NOT USB_DCD STREQUAL "dwc2" AND NOT USB_DCD STREQUAL "fsdev")
        message(
            FATAL_ERROR
            "Supported CherryUSB DCD selections: dwc2, fsdev"
        )
    endif()

    # 避免重复编译 lwrb
    get_target_property(
        sources
        ${target}
        SOURCES
    )
    get_target_property(
        source_dir
        ${target}
        SOURCE_DIR
    )
    set(
        lwrb
        "${toolbox}/libs/serial/lwrb/lwrb.c"
    )
    set(
        has_lwrb
        FALSE
    )
    foreach(
        source
        IN
        LISTS
        sources
    )
        get_filename_component(
            source_abs
            "${source}"
            ABSOLUTE
            BASE_DIR
            "${source_dir}"
        )
        if(source_abs STREQUAL lwrb)
            set(
                has_lwrb
                TRUE
            )
        endif()
    endforeach()
    if(NOT has_lwrb)
        target_sources(
            ${target}
            PRIVATE
            "${lwrb}"
        )
    endif()
    target_sources(
        ${target}
        PRIVATE
        ${toolbox}/libs/usb_serial/core/usb_serial.cpp
        ${toolbox}/libs/usb_serial/core/usb_serial_default.cpp
        ${cherry}/core/usbd_core.c
        ${cherry}/class/cdc/usbd_cdc_acm.c
        ${cherry}/port/${USB_DCD}/usb_dc_${USB_DCD}.c
        ${USB_PORT_SOURCES}
    )
    target_include_directories(
        ${target}
        PRIVATE
        ${toolbox}/libs/usb_serial
        ${toolbox}/libs/usb_serial/core
        ${cherry}/core
        ${cherry}/common
        ${cherry}/class/cdc
        ${cherry}/port/${USB_DCD}
        ${USB_PORT_INCLUDE_DIRS}
    )
    target_compile_features(
        ${target}
        PRIVATE
        c_std_11
        cxx_std_11
    )
    set_target_properties(
        ${target}
        PROPERTIES
        PANTHER_USB_SERIAL_ENABLED
        TRUE
    )
endfunction()
