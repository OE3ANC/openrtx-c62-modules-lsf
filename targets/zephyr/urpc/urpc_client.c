/*
 * urpc_client.c
 *
 *  Created on: Feb 1, 2016
 *      Author: rob
 */

#include <zephyr/zephyr.h>
#include <string.h>
#include "urpc.h"
#include "urpc_client.h"

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(urpc, CONFIG_LOG_DEFAULT_LEVEL);

#define URPC_ASYNC_QSIZE 16
#define URPC_SYNC_QSIZE 2
#define URPC_SYNC_TIMEOUT 500 // ms
#define URPC_CLIENT_STACK_SIZE 4096

static struct k_msgq async_queue, sync_queue;
// static QueueHandle_t async_queue, sync_queue;
static struct k_sem sync_sema;
// static SemaphoreHandle_t sync_sema; //, sync_sema;
static urpc_frame recv_frame;
static uint8_t client_state = URPC_STATE_RESET;
static uint8_t session_id = 0;
static urpc_cb *rpc_cb = NULL;

static int conn_status = 0;

int8_t urpc_connect(urpc_client_stub *stub)
{
	int8_t err;
	if (client_state < URPC_STATE_IDLE)
	{
		return URPC_ERROR;
	}
	err = stub->connect((urpc_client *)NULL, URPC_CONN_CLIENT, NULL);
	conn_status = 1;
	if (err == 0)
	{
		client_state = URPC_STATE_CONN;
	}
	return err;
}

static int8_t _urpc_wait_sync_client(uint32_t section_id, urpc_frame *frame)
{
	//Fixme: This may raise bug when the first urpc handshake do not use this API
	if (conn_status == 0) {
		return URPC_TIMEOUT;
	}
	if (k_msgq_get(&sync_queue, frame, K_MSEC(URPC_SYNC_TIMEOUT)) == 0) { // receive a message
		return URPC_SUCCESS;
	} else {
		return URPC_TIMEOUT;
	}
}

int8_t urpc_trans_sync_client(urpc_client_stub *stub, urpc_frame *send, urpc_frame *recv)
{
	int8_t err = URPC_SUCCESS, chn;

	if (client_state < URPC_STATE_IDLE)
	{
		return URPC_ERROR;
	}
	int key = irq_lock();
	send->header.session = ++session_id;
	irq_unlock(key);
	send->header.flags = URPC_FLAG_NOERR | URPC_FLAG_REQUEST | URPC_FLAG_SYNC;
	err = urpc_send_check(rpc_cb, send);
	if (err)
	{
		return err;
	}

	k_sem_take(&sync_sema, K_FOREVER);
	// xSemaphoreTake(sync_sema, portMAX_DELAY);

	k_msgq_purge(&sync_queue);
	// xQueueReset(sync_queue); // delete invalid sync-frames
	err = urpc_send((urpc_stub *)stub, URPC_CONN_CLIENT, send);

	if (err == URPC_SUCCESS)
	{
		err = _urpc_wait_sync_client(send->header.session, recv);
		stub->_peek(URPC_CONN_CLIENT, (uint8_t *)&recv_frame, 0); // receive next package
		k_sem_give(&sync_sema);
		if (err == URPC_SUCCESS)
		{
			err = urpc_recv_check(rpc_cb, recv);
			if (err == URPC_SUCCESS)
			{
				if (recv->header.session != send->header.session)
				{
					err = URPC_ERROR;
				}
			}
		}
		// error handler
		if (err)
		{
			chn = send->header.eps;
			if (rpc_cb->endpoints[chn].handles && rpc_cb->endpoints[chn].handles[0].handler)
			{
				send->header.magic = err;
				(rpc_cb->endpoints[chn].handles[0].handler)(send);
			}
		}
	}
	else
	{
		k_sem_give(&sync_sema);
		// xSemaphoreGive(sync_sema);
	}

	return err;
}

int8_t urpc_send_async_client(urpc_client_stub *stub, urpc_frame *frame)
{
	int8_t err;

	if (client_state < URPC_STATE_IDLE)
	{
		return URPC_ERROR;
	}
	int key = irq_lock();
	frame->header.session = ++session_id;
	irq_unlock(key);
	frame->header.flags = URPC_FLAG_NOERR | URPC_FLAG_REQUEST | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if (err)
	{
		return err;
	}

	return urpc_send((urpc_stub *)stub, URPC_CONN_CLIENT, frame);
}

int8_t urpc_client_attach(int8_t ep, urpc_handle *handle, int8_t hdlcnt)
{
	if (!rpc_cb || ep >= rpc_cb->ep_cnt)
		return URPC_ERROR;
	rpc_cb->endpoints[ep].handles = handle;
	rpc_cb->endpoints[ep].handles_cnt = hdlcnt;
	return URPC_SUCCESS;
}

int8_t urpc_open_event_client(urpc_client_stub *stub, urpc_frame *frame)
{
	int8_t err;

	if (client_state < URPC_STATE_IDLE)
	{
		return URPC_ERROR;
	}

	frame->header.session = ++session_id;
	frame->header.flags = URPC_FLAG_PUSH | URPC_FLAG_REQUEST | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if (err)
	{
		return err;
	}

	return urpc_send((urpc_stub *)stub, URPC_CONN_CLIENT, frame);
}

int8_t urpc_close_event_client(urpc_client_stub *stub, urpc_frame *frame)
{
	int8_t err;

	if (client_state < URPC_STATE_IDLE)
	{
		return URPC_ERROR;
	}

	frame->header.session = ++session_id;
	frame->header.flags = URPC_FLAG_NORM | URPC_FLAG_REQUEST | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if (err)
	{
		return err;
	}
	return urpc_send((urpc_stub *)stub, URPC_CONN_CLIENT, frame);
}

int8_t _urpc_recv_notify_client(urpc_client_stub *stub, urpc_connection *conn, uint8_t chn)
{
	int ret, err = 0;
	// BaseType_t resch, ret, err = 0;
	do
	{
		if (chn != recv_frame.header.eps)
		{
			err = URPC_INVALID_EP;
			break;
		}
		if (recv_frame.header.flags & URPC_FLAG_SYNC)
		{ // sync channel
			ret = k_msgq_put(&sync_queue, (uint8_t *)(&recv_frame), K_NO_WAIT);
			// ret = xQueueSendFromISR(sync_queue, (uint8_t *)(&recv_frame), &resch);
			// if (!uxQueueMessagesWaitingFromISR(sync_sema))
			// {
			// 	ret = xQueueSendFromISR(sync_queue, (uint8_t *)(&recv_frame), &resch);
			// }
			// else
			// {
			// 	err = URPC_INVALID_SYNC;
			// 	break;
			// }
		} else { // async channel
			ret = k_msgq_put(&async_queue, (uint8_t *)(&recv_frame), K_NO_WAIT);
			// ret = xQueueSendFromISR(async_queue, (uint8_t *)(&recv_frame), &resch);
		}
		if (ret != 0) {
			err = URPC_QUE_FULL;
		}
	} while (0);

	if (err)
	{
		if (rpc_cb->endpoints[chn].handles[0].handler)
		{
			recv_frame.header.magic = err;
			(rpc_cb->endpoints[chn].handles[0].handler)(&recv_frame);
		}
	}
	// receive next one
	if (recv_frame.header.flags & URPC_FLAG_SYNC) {
		ret = (k_msgq_num_free_get(&sync_queue) == 0);
		// ret = xQueueIsQueueFullFromISR(sync_queue);
	} else {
		// ret = xQueueIsQueueFullFromISR(async_queue);
		ret = (k_msgq_num_free_get(&async_queue) == 0);
	}

	if (!ret)
	{
		urpc_recv((urpc_stub *)stub, URPC_CONN_CLIENT, &recv_frame);
	}
	return ret;
}

static void urpc_task_client(void *param, void *param2, void *param3)
{
	urpc_frame frame;
	int8_t ret, chn;
	while (1)
	{
		if (k_msgq_get(&async_queue, &frame, K_FOREVER) == 0)
		{																					 // receive a message
			((urpc_client_stub *)param)->_peek(URPC_CONN_CLIENT, (uint8_t *)&recv_frame, 0); // receive next package
			ret = _urpc_handle_rpc(&frame, rpc_cb);
			if (ret)
			{
				// error handle
				chn = frame.header.eps;
				if (rpc_cb->endpoints[chn].handles[0].handler && rpc_cb->endpoints[chn].handles_cnt)
				{
					recv_frame.header.magic = ret;
					(rpc_cb->endpoints[chn].handles[0].handler)(&recv_frame);
				}
			}
		}
	}
}

int8_t urpc_init_client(urpc_client_stub *stub, urpc_cb *ctrl_block)
{
	static K_THREAD_STACK_DEFINE(xStack, URPC_CLIENT_STACK_SIZE);
	static struct k_thread thread;
	// static StackType_t xStack[URPC_CLIENT_STACK_SIZE];
	// static StaticTask_t xTaskBuffer;
	client_state = URPC_STATE_RESET;
	if (urpc_init(ctrl_block)) {
		return URPC_ERROR;
	}
	rpc_cb = ctrl_block;

	static char async_queue_buf[URPC_ASYNC_QSIZE * sizeof(urpc_frame)];
	k_msgq_init(&async_queue, async_queue_buf, sizeof(urpc_frame), URPC_ASYNC_QSIZE);
	static char sync_queue_buf[URPC_SYNC_QSIZE * sizeof(urpc_frame)];
	k_msgq_init(&sync_queue, sync_queue_buf, sizeof(urpc_frame), URPC_SYNC_QSIZE);
	k_sem_init(&sync_sema, 1, 1);
	// async_queue = xQueueCreate(URPC_ASYNC_QSIZE, sizeof(urpc_frame));
	// sync_queue = xQueueCreate(URPC_SYNC_QSIZE, sizeof(urpc_frame));
	// sync_sema = xSemaphoreCreateBinary();
	// xSemaphoreGive(sync_sema); // set initial value as 1
	// 						   //	xTaskCreate(urpc_task_client, "rpc_client", 2048, NULL, 23, NULL);
	
	k_tid_t kid = k_thread_create(&thread, xStack, K_THREAD_STACK_SIZEOF(xStack),
					urpc_task_client, stub, NULL, NULL,
					0, 0, K_NO_WAIT);

	k_thread_name_set(kid,"urpc_task_client");
	// xTaskCreateStatic(urpc_task_client, "rpc_client",
	// 				  URPC_CLIENT_STACK_SIZE, stub, 23, xStack, &xTaskBuffer);
	urpc_recv((urpc_stub *)stub, URPC_CONN_CLIENT, &recv_frame);
	client_state = URPC_STATE_IDLE;

	return stub->init_client((urpc_client *)NULL);
}
