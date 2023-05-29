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

#endif
