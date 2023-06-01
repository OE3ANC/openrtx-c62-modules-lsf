#ifndef __IC_MESSAGE_H__
#define __IC_MESSAGE_H__

#include <stdint.h>

#ifndef ARRSIZE
#define ARRSIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

#if CONFIG_LSF_IC_MESSAGE_DEPRECATED

#define IC_MESSAGE_DEPRECATED __attribute__((deprecated))
#define IC_MESSAGE_DEPRECATED_MSG(msg) __attribute__((deprecated(msg)))

#else

#define IC_MESSAGE_DEPRECATED
#define IC_MESSAGE_DEPRECATED_MSG(msg)

#endif

enum {
	IC_MESSAGE_ID_RESERVE_0 = 0,
	CLIENT_ID_RESERVE_0 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_0' instead") = IC_MESSAGE_ID_RESERVE_0,
	SERVICE_ID_RESERVE_0 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_0' instead") = IC_MESSAGE_ID_RESERVE_0,

	IC_MESSAGE_ID_RESERVE_1,
	CLIENT_ID_RESERVE_1 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_1' instead") = IC_MESSAGE_ID_RESERVE_1,
	SERVICE_ID_RESERVE_1 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_1' instead") = IC_MESSAGE_ID_RESERVE_1,

	IC_MESSAGE_ID_RESERVE_2,
	CLIENT_ID_RESERVE_2 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_2' instead") = IC_MESSAGE_ID_RESERVE_2,
	SERVICE_ID_RESERVE_2 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_2' instead") = IC_MESSAGE_ID_RESERVE_2,

	IC_MESSAGE_ID_RESERVE_3,
	CLIENT_ID_RESERVE_3 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_3' instead") = IC_MESSAGE_ID_RESERVE_3,
	SERVICE_ID_RESERVE_3 IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESERVE_3' instead") = IC_MESSAGE_ID_RESERVE_3,

	IC_MESSAGE_ID_OCR,
	CLIENT_ID_OCR IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_OCR' instead") = IC_MESSAGE_ID_OCR,
	SERVICE_ID_OCR IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_OCR' instead") = IC_MESSAGE_ID_OCR,

	IC_MESSAGE_ID_STREAM,
	CLIENT_ID_STREAM IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_STREAM' instead") = IC_MESSAGE_ID_STREAM,
	SERVICE_ID_STREAM IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_STREAM' instead") = IC_MESSAGE_ID_STREAM,

	IC_MESSAGE_ID_COMMON,
	CLIENT_ID_COMMON IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_COMMON' instead") = IC_MESSAGE_ID_COMMON,
	SERVICE_ID_COMMON IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_COMMON' instead") = IC_MESSAGE_ID_COMMON,
	
	IC_MESSAGE_ID_TTS,
	CLIENT_ID_TTS IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_TTS' instead") = IC_MESSAGE_ID_TTS,
	SERVICE_ID_TTS IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_TTS' instead") = IC_MESSAGE_ID_TTS,
	
	IC_MESSAGE_ID_TRANS,
	CLIENT_ID_TRANS IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_TRANS' instead") = IC_MESSAGE_ID_TRANS,
	SERVICE_ID_TRANS IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_TRANS' instead") = IC_MESSAGE_ID_TRANS,

	IC_MESSAGE_ID_MIC,
	CLIENT_ID_MIC IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_MIC' instead") = IC_MESSAGE_ID_MIC,
	SERVICE_ID_MIC IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_MIC' instead") = IC_MESSAGE_ID_MIC,
	
	IC_MESSAGE_ID_RESOURCE,
	CLIENT_ID_RESOURCE IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESOURCE' instead") = IC_MESSAGE_ID_RESOURCE,
	SERVICE_ID_RESOURCE IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_RESOURCE' instead") = IC_MESSAGE_ID_RESOURCE,
	
	IC_MESSAGE_ID_DISK_MEM,
	CLIENT_ID_DISK_MEM IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_DISK_MEM' instead") = IC_MESSAGE_ID_DISK_MEM,
	SERVICE_ID_DISK_MEM IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_DISK_MEM' instead") = IC_MESSAGE_ID_DISK_MEM,
	
	IC_MESSAGE_ID_CSP,
	CLIENT_ID_CSP IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_CSP' instead") = IC_MESSAGE_ID_CSP,
	SERVICE_ID_CSP IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_CSP' instead") = IC_MESSAGE_ID_CSP,
	
	IC_MESSAGE_ID_WSP,
	CLIENT_ID_WSP IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_WSP' instead") = IC_MESSAGE_ID_WSP,
	SERVICE_ID_WSP IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_WSP' instead") = IC_MESSAGE_ID_WSP,

	IC_MESSAGE_ID_COMP_RES,
	CLIENT_ID_COMP_RES IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_COMP_RES' instead") = IC_MESSAGE_ID_COMP_RES,
	SERVICE_ID_COMPONENTS_RES IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_ID_COMP_RES' instead") = IC_MESSAGE_ID_COMP_RES,

	IC_MESSAGE_ID_MAX = 0xFF,
};

typedef enum {
	IC_MESSAGE_MSG_TYPE_ERR,
	CLIENT_MSG_TYPE_ERR IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_ERR' instead")= IC_MESSAGE_MSG_TYPE_ERR,
	SERVICE_MSG_TYPE_ERR IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_ERR' instead") = IC_MESSAGE_MSG_TYPE_ERR,

	IC_MESSAGE_MSG_TYPE_CMD,
	CLIENT_MSG_TYPE_CMD IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_CMD' instead") = IC_MESSAGE_MSG_TYPE_CMD,
	SERVICE_MSG_TYPE_CMD IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_CMD' instead") = IC_MESSAGE_MSG_TYPE_CMD,

	IC_MESSAGE_MSG_TYPE_EVT,
	CLIENT_MSG_TYPE_EVT IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_EVT' instead") = IC_MESSAGE_MSG_TYPE_EVT,
	SERVICE_MSG_TYPE_EVT IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_EVT' instead") = IC_MESSAGE_MSG_TYPE_EVT,

	IC_MESSAGE_MSG_TYPE_STREAM,
	CLIENT_MSG_TYPE_STREAM IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_STREAM' instead") = IC_MESSAGE_MSG_TYPE_STREAM,
	SERVICE_MSG_TYPE_STREAM IC_MESSAGE_DEPRECATED_MSG("Please use the 'IC_MESSAGE_MSG_TYPE_STREAM' instead") = IC_MESSAGE_MSG_TYPE_STREAM,
} ic_message_msg_type_t;

typedef int32_t (*ic_message_callback_t)(ic_message_msg_type_t, uint8_t *, uint32_t);

int ic_message_init();
int ic_message_register_by_id(uint8_t service_id, ic_message_callback_t cb);
int ic_message_msg_send_by_id(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len);

enum {
    IC_MESSAGE_ERR_NONE = 0,
    IC_MESSAGE_ERR_NOT_NULL,
    IC_MESSAGE_ERR_ID_INVALID,
    IC_MESSAGE_ERR_PARAM_INVALID,
    IC_MESSAGE_ERR_INITED,
    IC_MESSAGE_ERR_URPC,
};

typedef ic_message_msg_type_t client_msg_type_t;

IC_MESSAGE_DEPRECATED_MSG("Please use the 'ic_message_int' function instead")
static inline int urpc_client_manager_init()
{
	return ic_message_init();
}

IC_MESSAGE_DEPRECATED_MSG("Please use the 'ic_message_register_by_id' function instead")
static inline int urpc_client_manager_register(uint8_t service_id, ic_message_callback_t cb)
{
	return ic_message_register_by_id(service_id, cb);
}

IC_MESSAGE_DEPRECATED_MSG("Please use the 'ic_message_msg_send_by_id' function instead")
static inline int urpc_client_manager_send_msg(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len)
{
	return ic_message_msg_send_by_id(service_id, type, msg, len);
}

typedef ic_message_msg_type_t service_msg_type_t;
typedef ic_message_callback_t service_callback_t;

IC_MESSAGE_DEPRECATED_MSG("Please use the 'ic_message_int' function instead")
static inline int service_manager_init()
{
	return ic_message_init();
}

IC_MESSAGE_DEPRECATED_MSG("Please use the 'ic_message_register_by_id' function instead")
static inline int service_manager_register(uint8_t service_id, service_callback_t cb)
{
	return ic_message_register_by_id(service_id, cb);
}

IC_MESSAGE_DEPRECATED_MSG("Please use the 'ic_message_msg_send_by_id' function instead")
static inline int service_manager_send_msg(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len)
{
	return ic_message_msg_send_by_id(service_id, type, msg, len);
}

#endif
