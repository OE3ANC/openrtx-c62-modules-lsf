#include <zephyr/zephyr.h>
#include "urpc.h"
#include "urpc_mbox.h"
#include "urpc_mbox_client.h"
#include "Driver_MBX.h"
#include "urpc_client.h"
#include "mbx_isr.h"

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(urpc, CONFIG_LOG_DEFAULT_LEVEL);

#define _FAST_FUNC_RO           __attribute__ ((section (".itcm")))

static urpc_client_stub URPC_MBOX_CLIENT_STUB;
K_SEM_DEFINE(send_sema, 0, 1);

//static urpc_endpoint *urpc_ep_array[URPC_EP_COUNT];
static _FAST_FUNC_RO int8_t mbox_cb(uint32_t event, uint32_t param)
{
	int8_t ret = 0;
	switch(event) {
		case CSK_MBX_EVENT_RECEIVE_COMPLETE:
			LOG_DBG("CSK_MBX_EVENT_RECEIVE_COMPLETE %d\r\n", param);
			ret = _urpc_recv_notify_client((urpc_client_stub *)&URPC_MBOX_CLIENT_STUB, URPC_CONN_CLIENT, param);
			break;
		case CSK_MBX_EVENT_SEND_COMPLETE:
			LOG_DBG("CSK_MBX_EVENT_SEND_COMPLETE %d\r\n", param);
			k_sem_give(&send_sema);
			break;
		default:
	//		CLOGD("rx err\n");
			break;
	}
	return ret;
}

urpc_client_stub* urpc_mbox_get_client_stub(void) {
    return &URPC_MBOX_CLIENT_STUB;
}

int8_t urpc_mbox_send_client(urpc_connection* s_conn, uint8_t* buf, uint16_t chn)
{
    k_sem_take(&send_sema, K_FOREVER);

	return urpc_mbox_send(s_conn, buf, chn);
}

int8_t urpc_mbox_init_client(urpc_client* client) {
    k_sem_give(&send_sema);
	MBX_Initialize(URPC_CONN_CLIENT, mbox_cb);
    return URPC_SUCCESS;
}

int8_t urpc_mbox_connect(urpc_client* client, urpc_connection* conn, urpc_frame* frame)
{
	//through end point 0, to connect server
	urpc_frame req, resp;
	int8_t err;

	req.header.eps = 0;
	req.rpc.dst_id = 1;
	req.rpc.src_id = 0xff;
	err = urpc_trans_sync_client((urpc_client_stub *)&URPC_MBOX_CLIENT_STUB, &req, &resp);
	if(err) { // server not ready
		//clear send_sema
        k_sem_give(&send_sema);
		return URPC_ERROR;
	}

    return URPC_SUCCESS;
}

int8_t urpc_mbox_peek_client(urpc_connection* s_conn, uint8_t* buf, uint16_t chn)
{
	uint32_t arg;

    int key = irq_lock();
	MBX_Control(s_conn, CSK_MBX_AP_CTRL_GET_RX, &arg);
	if(!arg) {
		// receive next
		MBX_Receive(s_conn, buf, chn);
		MBX_Control(s_conn, CSK_MBX_AP_CTRL_NOTIFY, NULL);
	}
    irq_unlock(key);
    return URPC_SUCCESS;
}

/* Note that this would be PROGMEM for embedded platformds */
static urpc_client_stub URPC_MBOX_CLIENT_STUB = {
    ._send       = &urpc_mbox_send_client,
    ._peek       = &urpc_mbox_peek_client,
    ._recv       = &urpc_mbox_recv,
    .init_client = &urpc_mbox_init_client,
    .connect     = &urpc_mbox_connect,
};
