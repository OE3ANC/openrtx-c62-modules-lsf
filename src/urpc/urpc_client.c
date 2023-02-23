/*
 * urpc_client.c
 *
 *  Created on: Feb 1, 2016
 *      Author: rob
 */
#include <string.h>
#include "urpc.h"
#include "urpc_client.h"
#include "lsf_os_port_internal.h"
// #include "FreeRTOS.h"
// #include "queue.h"
// #include "semphr.h"

#define URPC_ASYNC_QSIZE     16
#define URPC_SYNC_QSIZE      2
#define URPC_SYNC_TIMEOUT    500   //ms
#define URPC_CLIENT_STACK_SIZE  2048

static lsf_queue_t async_queue, sync_queue;
static lsf_sem_t sync_sema;	//, sync_sema;
static urpc_frame recv_frame;
static uint8_t client_state = URPC_STATE_RESET;
static uint8_t session_id = 0;
static urpc_cb *rpc_cb = NULL;

int8_t urpc_connect(urpc_client_stub* stub)
{
	int8_t err;
	if(client_state < URPC_STATE_IDLE) {
		return URPC_ERROR;
	}
    err = stub->connect((urpc_client* )NULL, URPC_CONN_CLIENT, NULL);
    if(err == 0) {
    	client_state = URPC_STATE_CONN;
    }
    return err;
}

static int8_t _urpc_wait_sync_client(uint32_t section_id, urpc_frame* frame)
{
	if(lsf_queue_receive(sync_queue, frame, URPC_SYNC_TIMEOUT * configTICK_RATE_HZ / 1000) == lsf_task_pass) { // receive a message
		return URPC_SUCCESS;
	} else {
		return URPC_TIMEOUT;
	}
}

int8_t urpc_trans_sync_client(urpc_client_stub* stub, urpc_frame* send, urpc_frame* recv)
{
	int8_t err = URPC_SUCCESS, chn;

	if(client_state < URPC_STATE_IDLE) {
		return URPC_ERROR;
	}
	lsf_task_enter_critcal();
	send->header.session = ++session_id;
	lsf_task_exit_critcal();
	send->header.flags = URPC_FLAG_NOERR | URPC_FLAG_REQUEST | URPC_FLAG_SYNC;
	err = urpc_send_check(rpc_cb, send);
	if(err) {
		return err;
	}

	lsf_sem_take(sync_sema, lsf_max_delay);

	lsf_queue_reset(sync_queue);  // delete invalid sync-frames
    err = urpc_send((urpc_stub*)stub, URPC_CONN_CLIENT, send);

    if(err == URPC_SUCCESS) {
    	err = _urpc_wait_sync_client(send->header.session, recv);
    	stub->_peek(URPC_CONN_CLIENT, (uint8_t *)&recv_frame, 0); // receive next package
    	lsf_sem_give(sync_sema);
    	if(err == URPC_SUCCESS) {
    		err = urpc_recv_check(rpc_cb, recv);
			if(err == URPC_SUCCESS) {
				if(recv->header.session != send->header.session) {
					err = URPC_ERROR;
				}
			}
    	}
    	// error handler
    	if(err) {
			chn = send->header.eps;
			if(rpc_cb->endpoints[chn].handles && rpc_cb->endpoints[chn].handles[0].handler) {
				send->header.magic = err;
				(rpc_cb->endpoints[chn].handles[0].handler)(send);
			}
    	}
    } else {
    	lsf_sem_give(sync_sema);
    }

    return err;
}

int8_t urpc_send_async_client(urpc_client_stub* stub, urpc_frame* frame)
{
	int8_t err;

	if(client_state < URPC_STATE_IDLE) {
		return URPC_ERROR;
	}
	lsf_task_enter_critcal();
	frame->header.session = ++session_id;
	lsf_task_exit_critcal();
	frame->header.flags = URPC_FLAG_NOERR | URPC_FLAG_REQUEST | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if(err) {
		return err;
	}

	printk("Enter urpc_send_async_client\n");

    return urpc_send((urpc_stub*)stub, URPC_CONN_CLIENT, frame);
}

int8_t urpc_open_event_client(urpc_client_stub* stub, urpc_frame* frame)
{
	int8_t err;

	if(client_state < URPC_STATE_IDLE) {
		return URPC_ERROR;
	}

	frame->header.session = ++session_id;
	frame->header.flags = URPC_FLAG_PUSH | URPC_FLAG_REQUEST | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if(err) {
		return err;
	}

    return urpc_send((urpc_stub*)stub, URPC_CONN_CLIENT, frame);
}

int8_t urpc_close_event_client(urpc_client_stub* stub, urpc_frame* frame)
{
	int8_t err;

	if(client_state < URPC_STATE_IDLE) {
		return URPC_ERROR;
	}

	frame->header.session = ++session_id;
	frame->header.flags = URPC_FLAG_NORM | URPC_FLAG_REQUEST | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if(err) {
		return err;
	}
    return urpc_send((urpc_stub*)stub, URPC_CONN_CLIENT, frame);
}



int8_t _urpc_recv_notify_client(urpc_client_stub* stub, urpc_connection* conn, uint8_t chn)
{
	lsf_base_type resch, ret, err = 0;
	do {
		if(chn != recv_frame.header.eps) {
			err = URPC_INVALID_EP;
			break;
		}
		if(recv_frame.header.flags & URPC_FLAG_SYNC) {   // sync channel
			if(!lsf_queue_messages_waiting_from_isr(sync_queue)) {
				ret = lsf_queue_send_from_isr(sync_queue, (uint8_t *)(&recv_frame), &resch);
			} else {
				err = URPC_INVALID_SYNC;
				break;
			}
		} else {   // async channel
			ret = lsf_queue_send_from_isr(async_queue, (uint8_t *)(&recv_frame), &resch);
		}
		if(ret == lsf_task_true) {
			portYIELD_FROM_ISR(resch);
		} else {
			err = URPC_QUE_FULL;
		}
	} while(0);

	if(err) {
		printk("Current chn: %d, ERR: %ld", chn, err);
		if(rpc_cb->endpoints[chn].handles && rpc_cb->endpoints[chn].handles[0].handler) {
			recv_frame.header.magic = err;
			(rpc_cb->endpoints[chn].handles[0].handler)(&recv_frame);
		}
	}
	// receive next one
	if(recv_frame.header.flags & URPC_FLAG_SYNC) {
		ret = lsf_queue_is_full_from_isr(sync_queue);
	} else {
		ret = lsf_queue_is_full_from_isr(async_queue);
	}

	if(!ret) {
		urpc_recv((urpc_stub*)stub, URPC_CONN_CLIENT, &recv_frame);
	}
	return ret;
}

static void urpc_task_client(void *param)
{
	urpc_frame frame;
    int8_t ret, chn;
	while(1) {
		if(lsf_queue_receive(async_queue, &(frame), lsf_max_delay) == lsf_task_pass) { // receive a message
			((urpc_client_stub *)param)->_peek(URPC_CONN_CLIENT, (uint8_t *)&recv_frame, 0); // receive next package
			ret = _urpc_handle_rpc(&frame, rpc_cb);
			if(ret) {
				// error handle
				chn = frame.header.eps;
				if(rpc_cb->endpoints[chn].handles[0].handler) {
					recv_frame.header.magic = ret;
					(rpc_cb->endpoints[chn].handles[0].handler)(&recv_frame);
				}
			}
		}
	}
}

int8_t urpc_init_client(urpc_client_stub* stub, urpc_cb *ctrl_block)
{
	static lsf_stack_t xStack[URPC_CLIENT_STACK_SIZE];
	static lsf_static_task_t xTaskBuffer;
	client_state = URPC_STATE_RESET;
	if(urpc_init(ctrl_block)) {
		return URPC_ERROR;
	}
	rpc_cb = ctrl_block;
	async_queue = lsf_queue_create(URPC_ASYNC_QSIZE, sizeof(urpc_frame));
	sync_queue = lsf_queue_create(URPC_SYNC_QSIZE, sizeof(urpc_frame));
	sync_sema = xSemaphoreCreateBinary();
	lsf_sem_give(sync_sema);  // set initial value as 1

	lsf_task_create_static(urpc_task_client, "rpc_client",
			URPC_CLIENT_STACK_SIZE, stub, 23, xStack, &xTaskBuffer);
	urpc_recv((urpc_stub*)stub, URPC_CONN_CLIENT, &recv_frame);
	client_state = URPC_STATE_IDLE;

    return stub->init_client((urpc_client*)NULL);
}

