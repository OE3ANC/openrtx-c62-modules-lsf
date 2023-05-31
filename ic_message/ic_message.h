#ifndef __IC_MESSAGE_H__
#define __IC_MESSAGE_H__

#include <stdint.h>

#ifndef CONFIG_IC_MESSAGE_EP_ID
#define CONFIG_IC_MESSAGE_EP_ID 5
#endif

#ifndef ARRSIZE
#define ARRSIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

enum {
	IC_MESSAGE_ID_RESERVE_0 = 0,
	IC_MESSAGE_ID_RESERVE_1,
	IC_MESSAGE_ID_RESERVE_2,
	IC_MESSAGE_ID_RESERVE_3,
	IC_MESSAGE_ID_OCR,
	IC_MESSAGE_ID_STREAM,
	IC_MESSAGE_ID_COMMON,
	IC_MESSAGE_ID_TTS,
	IC_MESSAGE_ID_TRANS,
	IC_MESSAGE_ID_MIC,
	IC_MESSAGE_ID_RESOURCE,
	IC_MESSAGE_ID_DISK_MEM,
	IC_MESSAGE_ID_CSP,
	IC_MESSAGE_ID_WSP,
	IC_MESSAGE_ID_COMP_RES,

	IC_MESSAGE_ID_MAX = 0xFF,
};

typedef enum {
	IC_MESSAGE_MSG_TYPE_ERR,
	CLIENT_MSG_TYPE_ERR = IC_MESSAGE_MSG_TYPE_ERR,
	SERVICE_MSG_TYPE_ERR = IC_MESSAGE_MSG_TYPE_ERR,

	IC_MESSAGE_MSG_TYPE_CMD,
	CLIENT_MSG_TYPE_CMD = IC_MESSAGE_MSG_TYPE_CMD,
	SERVICE_MSG_TYPE_CMD = IC_MESSAGE_MSG_TYPE_CMD,

	IC_MESSAGE_MSG_TYPE_EVT,
	CLIENT_MSG_TYPE_EVT = IC_MESSAGE_MSG_TYPE_EVT,
	SERVICE_MSG_TYPE_EVT = IC_MESSAGE_MSG_TYPE_EVT,

	IC_MESSAGE_MSG_TYPE_STREAM,
	CLIENT_MSG_TYPE_STREAM = IC_MESSAGE_MSG_TYPE_STREAM,
	SERVICE_MSG_TYPE_STREAM = IC_MESSAGE_MSG_TYPE_STREAM,
} ic_message_msg_type_t;

typedef int32_t (*ic_message_callback_t)(ic_message_msg_type_t, uint8_t *, uint32_t);

int ic_message_init();
int ic_message_register_by_id(uint8_t service_id, ic_message_callback_t cb);
int ic_message_msg_send_by_id(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len);

/* support ap */
#define CLIENT_ID_RESERVE_0 IC_MESSAGE_ID_RESERVE_0
#define CLIENT_ID_RESERVE_1 IC_MESSAGE_ID_RESERVE_1
#define CLIENT_ID_RESERVE_2 IC_MESSAGE_ID_RESERVE_2
#define CLIENT_ID_RESERVE_3 IC_MESSAGE_ID_RESERVE_3
#define CLIENT_ID_OCR IC_MESSAGE_ID_OCR
#define CLIENT_ID_STREAM IC_MESSAGE_ID_STREAM
#define CLIENT_ID_COMMON  IC_MESSAGE_ID_COMMON
#define CLIENT_ID_TTS IC_MESSAGE_ID_TTS
#define CLIENT_ID_TRANS IC_MESSAGE_ID_TRANS
#define CLIENT_ID_MIC IC_MESSAGE_ID_MIC
#define CLIENT_ID_RESOURCE IC_MESSAGE_ID_RESOURCE
#define CLIENT_ID_DISK_MEM IC_MESSAGE_ID_DISK_MEM
#define CLIENT_ID_CSP IC_MESSAGE_ID_CSP
#define CLIENT_ID_WSP IC_MESSAGE_ID_WSP
#define CLIENT_ID_COMP_RES IC_MESSAGE_ID_COMP_RES
#define CLIENT_ID_MAX IC_MESSAGE_ID_MAX

enum {
    IC_MESSAGE_ERR_NONE = 0,
    IC_MESSAGE_ERR_NOT_NULL,
    IC_MESSAGE_ERR_ID_INVALID,
    IC_MESSAGE_ERR_PARAM_INVALID,
    IC_MESSAGE_ERR_INITED,
    IC_MESSAGE_ERR_URPC,
};

typedef ic_message_msg_type_t client_msg_type_t;

static inline int urpc_client_manager_init()
{
	return ic_message_init();
}

static inline int urpc_client_manager_register(uint8_t service_id, ic_message_callback_t cb)
{
	return ic_message_register_by_id(service_id, cb);
}

static inline int urpc_client_manager_send_msg(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len)
{
	return ic_message_msg_send_by_id(service_id, type, msg, len);
}


/* support cp */
#define SERVICE_ID_RESERVE_0 IC_MESSAGE_ID_RESERVE_0
#define SERVICE_ID_RESERVE_1 IC_MESSAGE_ID_RESERVE_1
#define SERVICE_ID_RESERVE_2 IC_MESSAGE_ID_RESERVE_2
#define SERVICE_ID_RESERVE_3 IC_MESSAGE_ID_RESERVE_3
#define SERVICE_ID_OCR IC_MESSAGE_ID_OCR
#define SERVICE_ID_STREAM IC_MESSAGE_ID_STREAM
#define SERVICE_ID_COMMON  IC_MESSAGE_ID_COMMON
#define SERVICE_ID_TTS IC_MESSAGE_ID_TTS
#define SERVICE_ID_TRANS IC_MESSAGE_ID_TRANS
#define SERVICE_ID_MIC IC_MESSAGE_ID_MIC
#define SERVICE_ID_RESOURCE IC_MESSAGE_ID_RESOURCE
#define SERVICE_ID_DISK_MEM IC_MESSAGE_ID_DISK_MEM
#define SERVICE_ID_CSP IC_MESSAGE_ID_CSP
#define SERVICE_ID_WSP IC_MESSAGE_ID_WSP
#define SERVICE_ID_COMPONENTS_RES IC_MESSAGE_ID_COMP_RES
#define SERVICE_ID_MAX IC_MESSAGE_ID_MAX

typedef ic_message_msg_type_t service_msg_type_t;
typedef ic_message_callback_t service_callback_t;

static inline int service_manager_init()
{
	return ic_message_init();
}

static inline int service_manager_register(uint8_t service_id, service_callback_t cb)
{
	return ic_message_register_by_id(service_id, cb);
}

static inline int service_manager_send_msg(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len)
{
	return ic_message_msg_send_by_id(service_id, type, msg, len);
}

#endif
