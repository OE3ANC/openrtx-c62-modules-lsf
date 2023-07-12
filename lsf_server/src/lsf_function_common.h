#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "variant.h"

typedef struct {
    uint32_t function_id;   // 函数 ID
    const char *params;     // 函数入参类型列表
    const char *output;     // 函数返回类型
    int (*func)(void **args); // 函数
} LsfFunctionConfig;

#ifdef __cplusplus
}
#endif
