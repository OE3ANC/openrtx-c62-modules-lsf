#include "ic_message.h"
#include "urpc_api.h"
#include <string.h>

#if CONFIG_LSF_CLIENT
#include "rpc_client.h"
#include "ic_proxy.h"
#elif CONFIG_LSF_SERVER
#include "ic_service.h"
#include "rpc_server.h"
#include "venus_log.h"
#else
#error lsf type not configured
#endif


#ifndef NULL
#define NULL 0
#endif

#ifndef CONFIG_LSF_IC_MESSAGE_EP_ID
#error The value of CONFIG_LSF_IC_MESSAGE_EP_ID is not defined, uncomment this line to use the default value.
#define CONFIG_LSF_IC_MESSAGE_EP_ID 5
#endif

#if CONFIG_LSF_OS_XOS
/* FIXME: */
#define lsf_task_enter_critcal()
#define lsf_task_exit_critcal()
#endif

static ic_message_callback_t ic_message_cbs[IC_MESSAGE_ID_MAX] = {0};
static urpc_handle ic_message_ep_handles[IC_MESSAGE_ID_MAX] = {};

static void ic_message_urpc_handler(urpc_frame *frame)
{
	uint8_t id = frame->rpc.dst_id;
	
#if CONFIG_LSF_CLIENT
	printk("ic message recv, id:%d", id);
#else
	TRACE("ic message recv, id:%d", id);
#endif
	if (id >= IC_MESSAGE_ID_MAX) {
		/* error invalid id */
	}

	if (id == 0) {
		/* error id */
	} else {
		if (ic_message_cbs[id] != NULL) {
			int r = ic_message_cbs[id](IC_MESSAGE_MSG_TYPE_CMD, (uint8_t *)frame, 16);
			if (r) {
				/* handle error code */
			}
		}
	}
}

int ic_message_register_by_id(uint8_t id, ic_message_callback_t cb)
{
	if (id >= IC_MESSAGE_ID_MAX) {
		return IC_MESSAGE_ERR_ID_INVALID;
	}

	if (ic_message_cbs[id] != NULL) {
		return IC_MESSAGE_ERR_NOT_NULL;
	}

	lsf_task_enter_critcal();
	ic_message_cbs[id] = cb;
	lsf_task_exit_critcal();

	return IC_MESSAGE_ERR_NONE;
}

int ic_message_unregister_by_id(uint8_t id)
{
	if (id >= IC_MESSAGE_ID_MAX) {
		return IC_MESSAGE_ERR_ID_INVALID;
	}

	lsf_task_enter_critcal();
	ic_message_cbs[id] = NULL;
	lsf_task_exit_critcal();

	return IC_MESSAGE_ERR_NONE;
}

int ic_message_msg_send_by_id(uint8_t id, uint8_t type, uint8_t *msg, uint32_t len)
{
	urpc_frame frame[16] = { 0 };

	int r = 0;
	if (id >= IC_MESSAGE_ID_MAX) {
		return IC_MESSAGE_ERR_ID_INVALID;
	}

	if (len > 10 || msg == NULL ) {
		return IC_MESSAGE_ERR_PARAM_INVALID;
	}

	frame->header.eps = CONFIG_LSF_IC_MESSAGE_EP_ID;
	if (type == IC_MESSAGE_MSG_TYPE_EVT) {
		frame->rpc.dst_id = id;
		frame->rpc.src_id = id;
	} else if (type == IC_MESSAGE_MSG_TYPE_CMD) {
		frame->rpc.dst_id = id;
		frame->rpc.src_id = id;
		/* TODO: FIX ME */
	} else {
		return IC_MESSAGE_ERR_PARAM_INVALID;
	}

	memcpy(&frame->rpc.payload[0], msg, len);
	
#if CONFIG_LSF_CLIENT
	r = urpc_send_async_client(RPC_Client_stub, (urpc_frame *)&frame);
	printk("ic message send, id:%d, r:%d\n", id, r);
#elif CONFIG_LSF_SERVER
	TRACE("ic message send, id:%d, r:%d\n", id, r);
	r = urpc_push_event_server(RPC_Server_stub, (urpc_frame *)&frame);
#endif
	if (r) {
		return IC_MESSAGE_ERR_URPC;
	}
	return IC_MESSAGE_ERR_NONE;
}

int ic_message_init(void)
{
	uint8_t i;
	static uint8_t ic_message_inited = 0;

	if (ic_message_inited) {
		return IC_MESSAGE_ERR_INITED;
	}

	for (i = 0; i < IC_MESSAGE_ID_MAX; i++) {
		ic_message_ep_handles[i].flag = URPC_FLAG_ASYNC;
		ic_message_ep_handles[i].handler = ic_message_urpc_handler;
	}

#if CONFIG_LSF_CLIENT
	RPC_Client_init();
	IC_Proxy_init();
	RPC_Client_Start();

	urpc_client_attach(CONFIG_LSF_IC_MESSAGE_EP_ID, ic_message_ep_handles,
			   ARRSIZE(ic_message_ep_handles));
#elif CONFIG_LSF_SERVER
	RPC_Server_init();
	RPC_Server_Start();
	IC_Service_init();

	urpc_server_attach(CONFIG_LSF_IC_MESSAGE_EP_ID, ic_message_ep_handles,
			   ARRSIZE(ic_message_ep_handles));
#else
#error lsf config error
#endif

	ic_message_inited = 1;

	return IC_MESSAGE_ERR_NONE;
}
