# CherryUSB 源码来源

- 上游：https://github.com/cherry-embedded/CherryUSB
- 版本：1.6.1
- 固定提交：`324a48f15b2266e75a3e3ad8d3b553b330cab2fd`
- 许可证：Apache-2.0，见 `LICENSE`；各文件保留原版权声明。

本目录保留 USB Device CDC ACM 需要的上游文件：

- `core/usbd_core.c/.h`：设备协议栈核心。
- `class/cdc/usb_cdc.h`、`usbd_cdc_acm.c/.h`：CDC ACM。
- `common/`：上述核心和驱动实际引用的公共头文件；`usb_osal.h` 是核心的必要头文件，不包含 RTOS 实现。
- `port/dwc2/`：设备驱动、寄存器和参数头文件，用于现有 F4 适配。
- `port/fsdev/`：设备驱动和寄存器头文件，供后续自定义 MCU 端口选择。
- `VERSION`、`LICENSE` 和本来源记录。

Host/OTG 核心、其他 CDC 类、Host hub、RTOS 实现、上游 glue、模板和附属文档均未打包。不要把本目录当作完整的 CherryUSB 上游工程。

工具箱的配置桥接在上一级 `usb_config.h`，MCU glue 在 `core/hal`，不修改其他第三方文件。

本地补丁：`port/fsdev/usb_dc_fsdev.c` 在 `PANTHER_USB_STM32F1=1` 时通过
`pantherUsbSerialPullup()` 控制外部上拉，替代 F102/F103 不存在的 BCDR 寄存器访问；
其他平台保持原路径。升级时必须保留或重新审查此补丁。升级时按实际 include 依赖从新的固定提交提取源码，保留许可证，更新版本记录，并重新构建固件和执行板上收发验证。
