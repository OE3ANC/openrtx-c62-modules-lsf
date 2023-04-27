#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "lsf_function_common.h"

#include <stdint.h>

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

#ifdef __cplusplus
}
#endif
