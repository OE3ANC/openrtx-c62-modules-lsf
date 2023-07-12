#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdarg.h>

#include "lsf_function_common.h"

typedef enum {
    LSF_FUNCTION_TYPE_INT32 = 'i',
    LSF_FUNCTION_TYPE_POINTER = 'p',
    LSF_FUNCTION_TYPE_BUFFER = '*',
    LSF_FUNCTION_TYPE_LENGTH = '~',
    LSF_FUNCTION_TYPE_STRING = '$',
} LSF_FUNCTION_TYPE_TOKEN;

int LsfFunctionService_init(void);

int LsfFunctionService_addModule(uint32_t module_id,
                                 const LsfFunctionConfig *configs,
                                 uint32_t config_count);

int LsfFunctionService_getFunction(uint32_t module_id, uint32_t function_id,
                                   const LsfFunctionConfig **out_config);

int LsfFunctionService_invoke(uint32_t module_id, uint32_t function_id,
                              void *ret, va_list params);

#ifdef __cplusplus
}
#endif
