#include "lsf.h"
#include "lsf_function_common.h"

#include "urpc_api.h"
#include "rpc_client.h"

#include "ic_common.h"
#include "ic_funciton.h"
#include "ic_allocator.h"

#include "variant.h"

#define DEBUG 0
#include "venus_log.h"

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>

#define MODULE_MAX_COUNT 16

#if !DEBUG
#undef CLOGD
#define CLOGD(fmt, ...)
#endif

extern IC_Allocator *g_pAllocator;

static void _LsfFunctionService_err_handle(urpc_frame *frame);
static void _LsfFunctionService_dummy_handler(urpc_frame *frame);

static urpc_handle _rpc_client_function_handles[] = {
    {_LsfFunctionService_err_handle,
        URPC_FLAG_RESPONSE | URPC_FLAG_ASYNC, URPC_DESC("func_0")},
    {_LsfFunctionService_dummy_handler,
        URPC_FLAG_RESPONSE | URPC_FLAG_ASYNC, URPC_DESC("func_1")},
};

static struct {
    const LsfFunctionConfig *configs;
    uint32_t config_count;
} s_function_modules[MODULE_MAX_COUNT] = {0};

static bool _inited = false;

int LsfFunctionService_init(void)
{
    if (_inited) return IC_OK;
    _inited = true;

    RPC_Client_eps[RPC_CLIENT_EP_FUNCTION].handles = _rpc_client_function_handles;
    RPC_Client_eps[RPC_CLIENT_EP_FUNCTION].handles_cnt =
        sizeof(_rpc_client_function_handles) / sizeof(urpc_handle);

    return IC_OK;
}

int LsfFunctionService_addModule(uint32_t module_id,
                                 const LsfFunctionConfig *configs,
                                 uint32_t config_count)
{
    if (module_id > MODULE_MAX_COUNT) {
        CLOGE("module id %d out of range", module_id);
        return IC_ERROR;
    }

    // 检查每个 config 的合法性
    for (uint32_t i = 0; i < config_count; i++) {
        const LsfFunctionConfig *config = &configs[i];

        uint32_t params_cnt = strlen(config->params);

        for (uint32_t j = 0; j < params_cnt; j++) {
            switch (config->params[j]) {
                case LSF_FUNCTION_TYPE_INT32:
                    break;
                case LSF_FUNCTION_TYPE_POINTER:
                    if (j + 1 >= params_cnt || config->params[j + 1] != LSF_FUNCTION_TYPE_LENGTH) {
                        CLOGE("Invalid params declaration on module: %d, function %d"
                              " - A pointer param (%c) must be followed by a length param (%c)",
                              module_id, config->function_id, LSF_FUNCTION_TYPE_POINTER,
                              LSF_FUNCTION_TYPE_LENGTH);
                        return IC_ERROR;
                    }
                    break;
                case LSF_FUNCTION_TYPE_BUFFER:
                    if (j + 1 >= params_cnt || config->params[j + 1] != LSF_FUNCTION_TYPE_LENGTH) {
                        CLOGE("Invalid params declaration on module: %d, function %d"
                              " - A buffer param (%c) must be followed by a length param (%c)",
                              module_id, config->function_id, LSF_FUNCTION_TYPE_BUFFER,
                              LSF_FUNCTION_TYPE_LENGTH);
                        return IC_ERROR;
                    }
                    break;
                case LSF_FUNCTION_TYPE_LENGTH:
                    if (j == 0 || (config->params[j - 1] != LSF_FUNCTION_TYPE_POINTER &&
                                   config->params[j - 1] != LSF_FUNCTION_TYPE_BUFFER)) {
                        CLOGE("Invalid params declaration on module: %d, function %d"
                              " - A length param (%c) must be preceded by a pointer param (%c) or a buffer param (%c)",
                              module_id, config->function_id, LSF_FUNCTION_TYPE_LENGTH,
                              LSF_FUNCTION_TYPE_POINTER, LSF_FUNCTION_TYPE_BUFFER);
                        return IC_ERROR;
                    }
                    break;
                case LSF_FUNCTION_TYPE_STRING:
                    break;
                default:
                    CLOGE("Unsupported params type %c on module: %d, function %d",
                          config->params[j], module_id, config->function_id);
                    return IC_ERROR;
            }
        }

        uint32_t output_cnt = strlen(config->output);

        if (output_cnt > 1) {
            CLOGE("Only one output is allowed on module: %d, function %d",
                  module_id, config->function_id);
            return IC_ERROR;
        } else if (output_cnt == 1) {
            if (config->output[0] != LSF_FUNCTION_TYPE_INT32) {
                CLOGE("Unsupported output type %c on module: %d, function %d",
                      config->output[0], module_id, config->function_id);
                return IC_ERROR;
            }
        }
    }

    s_function_modules[module_id].configs = configs;
    s_function_modules[module_id].config_count = config_count;

    return IC_OK;
}

int LsfFunctionService_getFunction(uint32_t module_id, uint32_t function_id,
                                   const LsfFunctionConfig **out_config)
{
    if (module_id > MODULE_MAX_COUNT) {
        CLOGE("module id %d out of range", module_id);
        *out_config = NULL;
        return IC_ERROR;
    }

    if (s_function_modules[module_id].configs == NULL) {
        CLOGE("module %d not imported", module_id);
        *out_config = NULL;
        return IC_ERROR;
    }

    for (uint32_t i = 0; i < s_function_modules[module_id].config_count; i++) {
        if (s_function_modules[module_id].configs[i].function_id == function_id) {
            *out_config = &s_function_modules[module_id].configs[i];
            return IC_OK;
        }
    }

    *out_config = NULL;
    return IC_ERROR;
}

int LsfFunctionService_invoke(uint32_t module_id, uint32_t function_id,
                              void *ret, va_list params)
{
    const LsfFunctionConfig *config = NULL;
    if (LsfFunctionService_getFunction(module_id, function_id, &config) != 0) {
        CLOGE("module %d, function %d not found", module_id, function_id);
        return IC_ERROR;
    }

    CLOGD("invoke module %d, function %d", module_id, function_id);

    uint32_t params_cnt = strlen(config->params);

    LsfVariant *params_vars = (LsfVariant *)malloc(sizeof(LsfVariant) * params_cnt);

    // params_cnt + params_total_size
    size_t params_header_size = sizeof(uint32_t) + sizeof(uint32_t);
    size_t params_index_size = sizeof(uint32_t) * params_cnt;
    size_t params_body_size = 0;

    // 计算 body 总长度
    for (uint32_t i = 0; i < params_cnt; i++) {
        LsfVariant_init(&params_vars[i]);
        switch (config->params[i]) {
            case LSF_FUNCTION_TYPE_INT32: {
                params_vars[i].variant_type = type_uint;
                params_vars[i].u.uiVal = va_arg(params, int);
                params_body_size += LsfVariant_getMarshalSize(&params_vars[i]);
                CLOGD("* param %d: type=%c, val=%d", i, config->params[i],
                      params_vars[i].u.uiVal);
                break;
            }
            case LSF_FUNCTION_TYPE_POINTER: {
                // POINTER 的后面应该会接着一个 LENGTH
                // 已经在 addModule 时检查过了，此处无需再检查
                params_vars[i].variant_type = type_pointer;
                params_vars[i].u.pointer.pAddr = va_arg(params, void *);
                params_vars[i].u.pointer.size = va_arg(params, size_t);
                params_body_size += LsfVariant_getMarshalSize(&params_vars[i]);
                CLOGD("* param %d: type=%c, val=%p (%d)", i, config->params[i],
                      params_vars[i].u.pointer.pAddr,
                      params_vars[i].u.pointer.size);
                break;
            }
            case LSF_FUNCTION_TYPE_BUFFER: {
                // BUFFER 的后面应该会接着一个 LENGTH
                // 已经在 addModule 时检查过了，此处无需再检查
                params_vars[i].variant_type = type_membuf;
                params_vars[i].u.memBuf.pData = va_arg(params, void *);
                params_vars[i].u.memBuf.size = va_arg(params, size_t);
                params_body_size += LsfVariant_getMarshalSize(&params_vars[i]);
                CLOGD("* param %d: type=%c, val=%p (%d)", i, config->params[i],
                      params_vars[i].u.memBuf.pData,
                      params_vars[i].u.memBuf.size);
                break;
            }
            case LSF_FUNCTION_TYPE_LENGTH: {
                // 无需任何操作
                break;
            }
            case LSF_FUNCTION_TYPE_STRING: {
                char *str = va_arg(params, char *);
                params_vars[i].variant_type = type_membuf;
                params_vars[i].u.memBuf.pData = str;
                params_vars[i].u.memBuf.size = strlen(str) + 1;
                params_body_size += LsfVariant_getMarshalSize(&params_vars[i]);
                CLOGD("* param %d: type=%c, val=%s", i, config->params[i], str);
                break;
            }
            default:
                // 不可能到这里
                CLOGE("Unsupported params type %c", config->params[i]);
                IC_ASSERT(false);
        }
    }

    uint32_t params_total_size = params_header_size + params_index_size + params_body_size;

    uint8_t *params_buf = (uint8_t *)IC_Allocator_alloc(g_pAllocator, params_total_size);
    IC_ASSERT(params_buf != NULL);

    // 请求体结构:
    // - U32 参数总数
    // - U32 请求总长度
    // - U32 参数1长度
    // - U32 参数2长度
    // - ...
    // - U32 参数n长度
    // - 参数1
    // - 参数2
    // - ...
    // - 参数n

    uint8_t *params_header = &params_buf[0];
    write_u32(&params_header[0], params_cnt);
    write_u32(&params_header[4], params_total_size);

    uint8_t *params_index = &params_buf[params_header_size];
    uint8_t *params_body = &params_buf[params_header_size + params_index_size];

    uint32_t params_body_left = params_body_size;
    size_t item_size;
    for (uint32_t i = 0; i < params_cnt; i++) {
        LsfVariantClass_marshal(&params_vars[i], params_body, params_body_left, &item_size);
        write_u32(&params_index[4 * i], item_size);
        params_body += item_size;
        params_body_left -= item_size;
    }

    IC_Sharemem_updateAndDetach(params_buf, params_total_size);
    CLOGD("params_buf: %p (%d)", params_buf, params_total_size);

    urpc_frame buf;
    urpc_frame *frame = &buf;

    uint32_t remote = (module_id << 16) | function_id;
    write_u32(&frame->rpc.payload[0], remote);
    write_u32(&frame->rpc.payload[4], (uint32_t)params_buf);

    frame->header.eps = RPC_SERVER_EP_FUNCTION;
    frame->rpc.dst_id = 1;  // Invoke_handler
    frame->rpc.src_id = 1;  // dummy
    urpc_trans_sync_client(RPC_Client_stub, frame, frame);

    if (strlen(config->output) == 1) {
        char type = config->output[0];
        switch (type) {
            case LSF_FUNCTION_TYPE_INT32: {
                *(uint32_t *)ret = read_u32(&frame->rpc.payload[0]);
                break;
            }
            default:
                // 不可能到这里
                CLOGE("Unsupported output type %c", type);
                IC_ASSERT(false);
        }
    }

    IC_Allocator_free(g_pAllocator, params_buf);

    for (uint32_t i = 0; i < params_cnt; i++) {
        LsfVariant_clear(&params_vars[i]);
    }

    free(params_vars);

    return IC_OK;
}

static void _LsfFunctionService_err_handle(urpc_frame *frame)
{
    CLOGD("%s", __func__);
}

static void _LsfFunctionService_dummy_handler(urpc_frame *frame)
{
    CLOGD("%s", __func__);
}
