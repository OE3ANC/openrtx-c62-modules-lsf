#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdarg.h>

typedef struct {
    uint32_t function_id;   // 函数 ID
    const char *params;     // 函数入参类型列表
    const char *output;     // 函数返回类型
} LsfFunctionConfig;

#define LSF_FUNC_PROXY(module_id, function_id, func)                            \
    int func(void *ret, ...)                                                    \
    {                                                                           \
        va_list params;                                                         \
        va_start(params, ret);                                                  \
        int err = lsf_vinvoke(module_id, function_id, ret, params);             \
        va_end(params);                                                         \
        return err;                                                             \
    }

#define LSF_FUNC_CALL(func, ...)                                                \
    ({                                                                          \
        void *ret;                                                              \
        func((void *)&ret, __VA_ARGS__);                                        \
        ret;                                                                    \
    })

#ifdef __cplusplus
}
#endif
