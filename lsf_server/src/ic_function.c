#include "lsf.h"
#include "lsf_function_common.h"

#include "urpc_api.h"
#include "rpc_server.h"

#include "ic_common.h"
#include "ic_function.h"
#include "ic_allocator.h"

#include "variant.h"

#define DEBUG 0
#include "venus_log.h"

#include <stdlib.h>

#define MODULE_MAX_COUNT 16

#if !DEBUG
#undef CLOGD
#define CLOGD(fmt, ...)
#endif

extern IC_Allocator *g_pAllocator;

static void _LsfFunctionService_err_handle(urpc_frame *frame);
static void _LsfFunctionService_Invoke_handler(urpc_frame *frame);

static urpc_handle _rpc_server_func_handles[] = {
    {_LsfFunctionService_err_handle,
     URPC_FLAG_REQUEST | URPC_FLAG_ASYNC, URPC_DESC("func_0")},
    {_LsfFunctionService_Invoke_handler,
     URPC_FLAG_REQUEST | URPC_FLAG_SYNC, URPC_DESC("func_1")},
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

    RPC_Server_eps[RPC_SERVER_EP_FUNCTION].handles = _rpc_server_func_handles;
    RPC_Server_eps[RPC_SERVER_EP_FUNCTION].handles_cnt =
        sizeof(_rpc_server_func_handles) / sizeof(urpc_handle);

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

static void _LsfFunctionService_Invoke_handler(urpc_frame *frame)
{
    IC_ASSERT(frame != NULL);

    uint32_t remote = read_u32(&frame->rpc.payload[0]);
    uint8_t *params_buf = (uint8_t *)read_u32(&frame->rpc.payload[4]);

    uint32_t module_id = remote >> 16;
    uint32_t function_id = remote & 0xFFFF;

    const LsfFunctionConfig *config;
    if (LsfFunctionService_getFunction(module_id, function_id, &config) != IC_OK) {
        CLOGE("Failed to get function config for module %d, function %d",
              module_id, function_id);
        return;
    }

    CLOGD("invoke module %d, function %d", module_id, function_id);

    CLOGD("params_buf: %p", params_buf);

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

    uint32_t params_cnt = strlen(config->params);

    // params_cnt + params_total_size
    size_t params_header_size = sizeof(uint32_t) + sizeof(uint32_t);
    size_t params_index_size = sizeof(uint32_t) * params_cnt;
    IC_Sharemem_detach(params_buf, params_header_size + params_index_size);

    uint8_t *params_header = &params_buf[0];
    uint8_t *params_index = &params_buf[params_header_size];
    uint8_t *params_body = &params_buf[params_header_size + params_index_size];

    uint32_t params_cnt_remote = read_u32(&params_header[0]);
    if (params_cnt != params_cnt_remote) {
        CLOGE("Mismatch params count for module %d, function %d - local: %d vs remote: %d",
              module_id, function_id, params_cnt, params_cnt_remote);
        return;
    }

    uint32_t params_total_size = read_u32(&params_header[4]);
    IC_Sharemem_detach(params_buf, params_total_size);

    void **params = (void **)malloc(sizeof(void *) * params_cnt);

    size_t item_size, real_size;
    LsfVariant var;
    for (uint32_t i = 0; i < params_cnt; i++) {
        item_size = read_u32(&params_index[4 * i]);
        switch (config->params[i]) {
            case LSF_FUNCTION_TYPE_INT32: {
                LsfVariant_init(&var);
                var.variant_type = type_uint;
                LsfVariantClass_unmarshal(&var, params_body, item_size, &real_size);
                if (item_size != real_size) {
                    CLOGE("Failed to unmarshal param %d for module %d, function %d - Mismatch size",
                          i, module_id, function_id);
                    return;
                }
                params[i] = (void *)var.u.uiVal;
                params_body += item_size;
                CLOGD("* param %d: type=%c, val=%d", i, config->params[i],
                      var.u.uiVal);
                break;
            }
            case LSF_FUNCTION_TYPE_POINTER: {
                // POINTER 的后面应该会接着一个 LENGTH
                // 已经在 addModule 时检查过了，此处无需再检查
                LsfVariant_init(&var);
                var.variant_type = type_pointer;
                LsfVariantClass_unmarshal(&var, params_body, item_size, &real_size);
                if (item_size != real_size) {
                    CLOGE("Failed to unmarshal param %d for module %d, function %d - Mismatch size",
                          i, module_id, function_id);
                    return;
                }
                params[i] = (void *)var.u.pointer.pAddr;
                params[i + 1] = (void *)var.u.pointer.size;
                params_body += item_size;
                CLOGD("* param %d: type=%c, val=%p (%d)", i, config->params[i],
                      var.u.pointer.pAddr, var.u.pointer.size);
                break;
            }
            case LSF_FUNCTION_TYPE_BUFFER: {
                // BUFFER 的后面应该会接着一个 LENGTH
                // 已经在 addModule 时检查过了，此处无需再检查
                LsfVariant_init(&var);
                var.variant_type = type_membuf;
                LsfVariantClass_unmarshal(&var, params_body, item_size, &real_size);
                if (item_size != real_size) {
                    CLOGE("Failed to unmarshal param %d for module %d, function %d - Mismatch size",
                          i, module_id, function_id);
                    return;
                }
                params[i] = (void *)var.u.memBuf.pData;
                params[i + 1] = (void *)var.u.memBuf.size;
                params_body += item_size;
                CLOGD("* param %d: type=%c, val=%p (%d)", i, config->params[i],
                      var.u.memBuf.pData, var.u.memBuf.size);
                break;
            }
            case LSF_FUNCTION_TYPE_LENGTH: {
                // 无需任何操作
                break;
            }
            case LSF_FUNCTION_TYPE_STRING: {
                LsfVariant_init(&var);
                var.variant_type = type_membuf;
                LsfVariantClass_unmarshal(&var, params_body, item_size, &real_size);
                if (item_size != real_size) {
                    CLOGE("Failed to unmarshal param %d for module %d, function %d - Mismatch size",
                          i, module_id, function_id);
                    return;
                }
                params[i] = (void *)var.u.memBuf.pData;
                params_body += item_size;
                CLOGD("* param %d: type=%c, val=%s", i, config->params[i],
                      var.u.memBuf.pData);
                break;
            }
            default:
                // 不可能到这里
                CLOGE("Unsupported params type %c", config->params[i]);
                IC_ASSERT(false);
        }
    }

    uint32_t ret = config->func(params);

    free(params);

    if (strlen(config->output) == 1) {
        write_u32(&frame->rpc.payload[0], ret);
    }

    uint8_t src_id = frame->rpc.dst_id;
    frame->rpc.dst_id = frame->rpc.src_id;
    frame->rpc.src_id = src_id;
    urpc_send_sync_server(RPC_Server_stub, frame);
}

static void _LsfFunctionService_err_handle(urpc_frame *frame)
{
    CLOGD("%s", __func__);
}
