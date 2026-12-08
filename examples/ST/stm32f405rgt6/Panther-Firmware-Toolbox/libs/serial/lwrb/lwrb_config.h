#ifndef SERIAL_LWRB_CONFIG_H
#define SERIAL_LWRB_CONFIG_H

// SERIAL 的所有环形缓冲访问均由保存/恢复 PRIMASK 的临界区保护。
// 统一 C/C++ 数据布局，避免依赖工具链对 C11 原子类型的 C++ 支持。
// 直接调用本目录的 lwrb_* API 时，也必须自行保证互斥访问。
#ifndef LWRB_DISABLE_ATOMIC
#define LWRB_DISABLE_ATOMIC
#endif

#endif
