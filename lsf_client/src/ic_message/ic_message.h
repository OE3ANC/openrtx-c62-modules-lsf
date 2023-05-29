#ifndef __IC_MESSAGE_H__
#define __IC_MESSAGE_H__

#define IC_MESSAGE_ID_OCR 1
#define IC_MESSAGE_ID_TTS 2
#define IC_MESSAGE_ID_TRANS 3
#define IC_MESSAGE_ID_MIC 4
#define IC_MESSAGE_ID_RESOURCE 5
#define IC_MESSAGE_ID_DISK_MEM 6

#define IC_MESSAGE_ID_MAX CONFIG_IC_MESSAGE_ID_MAX

enum {
    IC_MESSAGE_ERR_NONE = 0,
    IC_MESSAGE_ERR_NOT_NULL= 1,
    IC_MESSAGE_ERR_ID_INVALID= 2,
};


typedef enum {
	IC_MESSAGE_MSG_TYPE_ERR,
	IC_MESSAGE_MSG_TYPE_CMD,
	IC_MESSAGE_MSG_TYPE_EVT,
	IC_MESSAGE_MSG_TYPE_STREAM,
} ic_message_msg_type_t;

typedef int32_t (*ic_message_callback_t)(ic_message_msg_type_t, uint8_t *, uint32_t);

int service_manager_init();
int service_manager_register(uint8_t service_id, ic_message_callback_t cb);
int service_manager_send_msg(uint8_t service_id, uint8_t type, uint8_t *msg, uint32_t len);

#if defined(CONFIG_SERVICE_MANAGER_X)

#define  service_callback_t ic_message_callback_t
#define  service_msg_type_t ic_message_msg_type_t

#define service_manager_init ic_message_init
#define service_manager_register service_manager_register
#define service_manager_send_msg service_manager_send_msg

#endif

#endif
