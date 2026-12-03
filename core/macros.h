/** 
 * Panther Firmware Toolbox
 */


#pragma once   // 只包含一次

#ifndef __has_include               // 如果编译器不支持 __has_include
    #define __has_include(...) 1    // 定义 __has_include 为 1
#endif

// 检查变量的值，1表真
#define IS_ENA(a)           _IS_ENA( CONCAT(_IS_,CONCAT(ENA_,a)) )  // 判断a是否为1、0x1、TRUE，如果是返回1，否则返回0
#define IS_DIS(a)           _IS_DIS( CONCAT(_IS_,CONCAT(DIS_,a)) )  // 判断a是否为0，如果是返回1，否则返回0
#define IS_ALL_ENA(a...)    (DO(IS_ENA,&&,a))
#define IS_ALL_DIS(a...)    (DO(IS_DIS,&&,a))

#define TERN(o,a,b)      CONCAT(_TERN_,IS_ENA(o))(a,b)  // o启用时选 a，否则选 b

////////////////////////////////////////////////////////////////////////////////////////////////
 // 拼接字符
#define _CONCAT(a,b...) a##b            
#define CONCAT(a,b...) _CONCAT(a,b)    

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



