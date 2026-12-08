/** 
 * Panther Firmware Toolbox 豹式固件工具箱
 * 功能：编译时配置选项的宏定义
 * 特性：允许开发者根据不同的需求启用或禁用特定功能，从而实现灵活的功能配置。
 */


#pragma once 

#include <string.h> // memset、memcpy

#ifndef __has_include               // 如果编译器不支持 __has_include
    #define __has_include(...) 1    // 定义 __has_include 为 1
#endif


#ifdef __cplusplus
    #define STATIC_ASSERT(c,m) static_assert(c,m)
#else
    #define STATIC_ASSERT(c,m) _Static_assert(c,m)
#endif

#ifndef UNUSED
    #define UNUSED(x) (void)(x) 
#endif


// 编译器属性
#define FORCE_INLINE    __attribute__((always_inline)) inline   // 强制内联 适用于 GCC 和 Clang 编译器
#define NO_INLINE       __attribute__((noinline))               // 禁止内联 适用于 GCC 和 Clang 编译器
#define _UNUSED         __attribute__((unused))                 // 标记未使用的变量或函数
#define __O0            __attribute__((optimize("O0")))         // 不优化，方便单步调试
#define __Og            __attribute__((optimize("Og")))         // 便于调试的优化，保留调试信息
#define __Os            __attribute__((optimize("Os")))         // 优化体积
#define __O1            __attribute__((optimize("O1")))         // 基础优化
#define __O2            __attribute__((optimize("O2")))         // 中等优化
#define __O3            __attribute__((optimize("O3")))         // 高级优化

// 位操作
#define BIT_MASK(b)     (1UL << (b))            // 生成位掩码，b 范围为 0～31
#define BIT_CHECK(v,b)  (!!((v) & BIT_MASK(b)))  // 检查 v 的第 b 位是否为 1
#define BIT_SET(v,b)    ((v) |= BIT_MASK(b))     // 将 v 的第 b 位设置为 1
#define BIT_RESET(v,b)  ((v) &= ~BIT_MASK(b))    // 将 v 的第 b 位重置为 0
#define BIT_TOGGLE(v,b) ((v) ^= BIT_MASK(b))     // 将 v 的第 b 位取反
#define BIT_SET_TO(v,b,f)  do {if (f) BIT_SET(v,b); else   BIT_RESET(v,b);} while (0)   // 根据 f 的值设置 v 的第 b 位为 1 或 0

//

// 转换字符串
#define STRINGIFY(a)    _STRINGIFY(a)      // 转换为字符串
#define CHARIFY(a)      _STRINGIFY(a)[0]   // 转换为字符串并取第一个字符

// 拼接字符
#define CONCAT(a,b...)  _CONCAT(a,b)  

// 检查变量
#define IS_ENA(a)           _IS_ENA( CONCAT(_IS_,CONCAT(ENA_,a)) )  // 判断a是否为1、0x1、TRUE，如果是，返回1，否则返回0
#define IS_DIS(a)           _IS_DIS( CONCAT(_IS_,CONCAT(DIS_,a)) )  // 判断a是否为0
#define IS_ALL_ENA(a...)    (DO(IS_ENA,&&,a))                       // 判断所有参数是否都为启用状态
#define IS_ALL_DIS(a...)    (DO(IS_DIS,&&,a))                       // 判断所有参数是否都为禁用状态
#define IS_ANY_ENA(a...)    (DO(IS_ENA,||,a))                       // 判断是否有参数为启用状态
#define IS_ANY_DIS(a...)    (DO(IS_DIS,||,a))                       // 判断是否有参数为禁用状态
#define ENABLED_CNT(a...)   (DO(IS_ENA,+,a))                        // 统计启用参数的个数
#define MULTIPLE_ENA(a...)  (ENABLED_CNT(a) > 1)                    // 判断是否有多个启用参数

// 三元选择
#define TERN(o,a,b)      CONCAT(_TERN_,IS_ENA(o))(a,b)  // o启用时选 a，否则选 b
#define TERN0(o,a)       CONCAT(_TERN_,IS_ENA(o))(a,0)  // o启用时选 a，否则选 0
#define TERN1(o,a)       CONCAT(_TERN_,IS_ENA(o))(a,1)  // o启用时选 a，否则选 1
#define IF_DIS(o,a)      TERN(o,0,a)                    // o启用时选 0，否则选 a
#define CALL_IF_ENA(o,f) TERN(o,f,_OMIT)                // o启用时调用 f，否则忽略
#define PLUS_IF_ENA(o,a)    TERN(o,+(a),)               // o启用时生成 +(a)，否则忽略
#define MINUS_IF_ENA(o,a)   TERN(o,-(a),)               // o启用时生成 -(a)，否则忽略
#define MUL_IF_ENA(o,a)     TERN(o,*(a),)               // o启用时生成 *(a)，否则忽略
#define DIV_IF_ENA(o,a)     TERN(o,/(a),)               // o启用时生成 /(a)，否则忽略
#define MOD_IF_ENA(o,a)     TERN(o,%(a),)               // o启用时生成 %(a)，否则忽略
#define SUM_IF_ENA(o,a,b)   TERN(o,((a)+(b)),(a))           // o启用时生成 (a)+(b)，否则生成 a
#define SUB_IF_ENA(o,a,b)   TERN(o,((a)-(b)),(a))           // o启用时生成 (a)-(b)，否则生成 a
#define SCALE_UP_IF_ENA(o,a,b)   TERN(o,((a)*(b)),(a))      // o启用时生成 (a)*(b)，否则生成 a
#define SCALE_DOWN_IF_ENA(o,a,b) TERN(o,((a)/(b)),(a))      // o启用时生成 (a)/(b)，否则生成 a

// 数值与字符辅助
#define IS_WITHIN(n,l,h)       ((n) >= (l) && (n) <= (h))   // 判断 n 是否在 [l,h] 范围内
#define IS_EOL(c)           ((c) == '\n' || (c) == '\r')    // 判断 c 是否为换行符或回车符
#define IS_NUMERIC(c)       IS_WITHIN(c,'0','9')            // 判断 c 是否为数字字符
#define IS_DECIMAL(c)       (IS_NUMERIC(c) || (c) == '.')   // 判断 c 是否为数字字符或小数点
#define CHAR_TO_HEX(c)      (IS_NUMERIC(c) ? (c) - '0' : IS_WITHIN(c,'a','f') ? (c) - 'a' + 10 : IS_WITHIN(c,'A','F') ? (c) - 'A' + 10 : -1) // 十六进制字符转数值，无效字符返回 -1
#define IS_NUMERIC_SIGNED(c) (IS_NUMERIC(c) || (c) == '-' || (c) == '+') // 判断 c 是否为数字字符或正负号
#define IS_DECIMAL_SIGNED(c) (IS_DECIMAL(c) || (c) == '-' || (c) == '+') // 判断 c 是否为数字字符、小数点或正负号

// 数值运算
#define CEILING(x,y)        (((x) + (y) - 1) / (y))         // 非负整数除以正整数，结果向上取整

// 参数可能重复求值，请勿传入带副作用的表达式
#ifndef MIN
#define MIN(a,b)           ((a) < (b) ? (a) : (b))                 // 取较小值
#endif
#ifndef MAX
#define MAX(a,b)           ((a) > (b) ? (a) : (b))                 // 取较大值
#endif
#define CLAMP(v,l,h)       ((v) < (l) ? (l) : ((v) > (h) ? (h) : (v)))  // 限制到 [l,h]，要求 l <= h
#define SWAP(a,b)          do { __typeof__(a) _swap_temp = (a); (a) = (b); (b) = _swap_temp; } while (0) // 交换两个同类型变量，适用于 GCC / Clang
#define ALIGN_UP(n,a)      ((n) / (a) * (a) + ((n) % (a) ? (a) : 0))    // 非负整数向上对齐，要求 a > 0 且结果不溢出
#define ALIGN_DOWN(n,a)    ((n) / (a) * (a))                            // 非负整数向下对齐，要求 a > 0

#undef ABS
#ifdef __cplusplus
    template <class T> static constexpr const T ABS(const T v) { return v >= 0 ? v : -v; } // 取绝对值
#else
    #define ABS(a) ({__typeof__(a) _a = (a); _a >= 0 ? _a : -_a;}) // 取绝对值，参数只求值一次
#endif

#define UNEAR_ZERO(x)       ((x) < 0.000001f)                           // 判断非负数 x 是否接近零
#define NEAR_ZERO(x)        IS_WITHIN(x,-0.000001f,0.000001f)           // 判断 x 是否接近零，包含边界
#define NEAR(x,y)           NEAR_ZERO((x)-(y))                          // 判断 x 与 y 是否接近



// 数组与对象辅助
#define ARRAY_CNT(a)        (sizeof(a) / sizeof((a)[0]))    // 获取数组元素个数
#define ARRAY_ZERO(a)       memset((void *)(a),0,sizeof(a)) // 将数组的全部字节清零
#define OBJ_ZERO(a)         memset(&(a),0,sizeof(a))        // 将对象的全部字节清零
#define ARRAY_COPY(a,b) do { \
                            STATIC_ASSERT(sizeof((a)[0]) == sizeof((b)[0]), "ARRAY_COPY: '" STRINGIFY(a) "' and '" STRINGIFY(b) "' element sizes don't match!"); \
                            memcpy(&(a)[0],&(b)[0],sizeof(a) < sizeof(b) ? sizeof(a) : sizeof(b)); \
                            } while (0)                     // 将 b 复制到 a，复制字节数取两者较小值

#define NOOP ((void)0)      // 空操作，什么都不做

////////////////////////////////////////////////////////////////////////////////////////////////



#define _STRINGIFY(a)    #a

#define _CONCAT(a,b...) a##b            
  

#define _IS_ENA_        ~,1
#define _IS_ENA_1       ~,1
#define _IS_ENA_0x1     ~,1
#define _IS_ENA_true    ~,1

#define _IS_DIS_0       ~,1
#define _IS_DIS_false   ~,1         

#define _IS_ENA(a...)   IS_PROBE(a)
#define _IS_DIS(a...)   IS_PROBE(a)

#define IS_PROBE(a...)  IS_SECOND(a, 0)    // 如果a是一位参数，返回0；如果a的第二个参数是1，返回1


#define IS_FIRST(a,...)     a               // 取第一个参数
#define IS_SECOND(a,b,...)  b               // 取第二个参数
#define IS_THIRD(a,b,c,...) c               // 取第三个参数

#define DO(f,op,a...)           DO_NUM(f,op,ARG_NUM(a),a)
#define DO_NUM(f,op,c,a...)     DO_N(f,op,c,a)
#define DO_N(f,op,c,a...)       _DO_##c(f,op,a)

#define _ARG_NUM(_,n,m,l,k,j,i,h,g,f,e,d,c,b,a,Z,Y,X,W,V,U,T,S,R,Q,P,O,N,M,L,K,J,I,H,G,F,E,D,C,B,A,OUT,...) OUT
#define ARG_NUM(V...) _ARG_NUM(0,V,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0)

#define _DO_1(f,op,a)       (f(a))
#define _DO_2(f,op,a,b)     (f(a)) op (f(b))
#define _DO_3(f,op,a,b...)  (f(a)) op _DO_2(f,op,b)
#define _DO_4(f,op,a,b...)  (f(a)) op _DO_3(f,op,b)
#define _DO_5(f,op,a,b...)  (f(a)) op _DO_4(f,op,b)
#define _DO_6(f,op,a,b...)  (f(a)) op _DO_5(f,op,b)
#define _DO_7(f,op,a,b...)  (f(a)) op _DO_6(f,op,b)
#define _DO_8(f,op,a,b...)  (f(a)) op _DO_7(f,op,b)
#define _DO_9(f,op,a,b...)  (f(a)) op _DO_8(f,op,b)
#define _DO_10(f,op,a,b...) (f(a)) op _DO_9(f,op,b)
#define _DO_11(f,op,a,b...) (f(a)) op _DO_10(f,op,b)
#define _DO_12(f,op,a,b...) (f(a)) op _DO_11(f,op,b)
#define _DO_13(f,op,a,b...) (f(a)) op _DO_12(f,op,b)
#define _DO_14(f,op,a,b...) (f(a)) op _DO_13(f,op,b)
#define _DO_15(f,op,a,b...) (f(a)) op _DO_14(f,op,b)
#define _DO_16(f,op,a,b...) (f(a)) op _DO_15(f,op,b)
#define _DO_17(f,op,a,b...) (f(a)) op _DO_16(f,op,b)
#define _DO_18(f,op,a,b...) (f(a)) op _DO_17(f,op,b)
#define _DO_19(f,op,a,b...) (f(a)) op _DO_18(f,op,b)
#define _DO_20(f,op,a,b...) (f(a)) op _DO_19(f,op,b)
#define _DO_21(f,op,a,b...) (f(a)) op _DO_20(f,op,b)
#define _DO_22(f,op,a,b...) (f(a)) op _DO_21(f,op,b)
#define _DO_23(f,op,a,b...) (f(a)) op _DO_22(f,op,b)
#define _DO_24(f,op,a,b...) (f(a)) op _DO_23(f,op,b)
#define _DO_25(f,op,a,b...) (f(a)) op _DO_24(f,op,b)
#define _DO_26(f,op,a,b...) (f(a)) op _DO_25(f,op,b)
#define _DO_27(f,op,a,b...) (f(a)) op _DO_26(f,op,b)
#define _DO_28(f,op,a,b...) (f(a)) op _DO_27(f,op,b)
#define _DO_29(f,op,a,b...) (f(a)) op _DO_28(f,op,b)
#define _DO_30(f,op,a,b...) (f(a)) op _DO_29(f,op,b)
#define _DO_31(f,op,a,b...) (f(a)) op _DO_30(f,op,b)
#define _DO_32(f,op,a,b...) (f(a)) op _DO_31(f,op,b)
#define _DO_33(f,op,a,b...) (f(a)) op _DO_32(f,op,b)
#define _DO_34(f,op,a,b...) (f(a)) op _DO_33(f,op,b)
#define _DO_35(f,op,a,b...) (f(a)) op _DO_34(f,op,b)
#define _DO_36(f,op,a,b...) (f(a)) op _DO_35(f,op,b)
#define _DO_37(f,op,a,b...) (f(a)) op _DO_36(f,op,b)
#define _DO_38(f,op,a,b...) (f(a)) op _DO_37(f,op,b)
#define _DO_39(f,op,a,b...) (f(a)) op _DO_38(f,op,b)
#define _DO_40(f,op,a,b...) (f(a)) op _DO_39(f,op,b)

#define _TERN_0(a,b)     b
#define _TERN_1(a,b)     a

#define _OMIT(...)                                    // 吞掉参数，不生成任何代码



