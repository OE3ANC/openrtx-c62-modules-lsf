/*
 * urpc_server.c
 *
 *  Created on: Jan 30, 2016
 *      Author: rob
 */
#include <zephyr/zephyr.h>
#include <string.h>
#include "urpc_server.h"
#include "urpc.h"
#include "urpc_client.h"
//#include "FreeRTOS.h"
//#include "queue.h"
//#include "semphr.h"

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(urpc, CONFIG_LOG_DEFAULT_LEVEL);

#define URPC_ASYNC_QSIZE     16
#define URPC_SYNC_QSIZE      2
#define URPC_SYNC_TIMEOUT    500   //ms
#define URPC_SERVER_STACK_SIZE  2048

static struct k_msgq async_queue, sync_queue;
// static QueueHandle_t async_queue, sync_queue;
static urpc_frame recv_frame;
static uint8_t server_state = URPC_STATE_RESET;
static uint8_t session_id = 0;
static urpc_cb *rpc_cb = NULL;

int8_t urpc_accept(urpc_server_stub* stub)
{
	if(server_state < URPC_STATE_IDLE) {
		return URPC_ERROR;
	}
	int8_t err = stub->accept((urpc_server*)NULL, URPC_CONN_SERVER, NULL);
	if(err == URPC_SUCCESS) {
		server_state = URPC_STATE_CONN;
	}
    return err;
}

static void urpc_sync_task_server(void *param, void *param2, void *param3)
{
	urpc_frame frame;
	int8_t ret, chn;

	while(1) {
		if(k_msgq_get(&sync_queue, &frame, K_FOREVER) == 0) { // receive a message
		// if(xQueueReceive(sync_queue, &(frame), portMAX_DELAY) == pdPASS) { // receive a message
			((urpc_server_stub *)param)->_peek(URPC_CONN_SERVER, (uint8_t *)&recv_frame, 0); // receive next package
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

static void urpc_async_task_server(void *param, void *param2, void *param3)
{
	urpc_frame frame;
	int8_t ret, chn;

	while(1) {

		if(k_msgq_get(&async_queue, &frame, K_FOREVER) == 0) { // receive a message
		// if(xQueueReceive(async_queue, &(frame), portMAX_DELAY) == pdPASS) { // receive a message
			((urpc_server_stub *)param)->_peek(URPC_CONN_SERVER, (uint8_t *)&recv_frame, 0); // receive next package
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

int8_t _urpc_recv_notify_server(urpc_server_stub* stub, urpc_connection* conn, uint8_t chn)
{
	int ret, err = 0;
	// BaseType_t resch, ret, err = 0;

	do {
		if(chn != recv_frame.header.eps) {
			err = URPC_INVALID_EP;
			break;
		}
		if(recv_frame.header.flags & URPC_FLAG_SYNC) {   // sync channel
			ret = k_msgq_put(&sync_queue, (uint8_t *)(&recv_frame), K_NO_WAIT);
		} else {  // async channels
			ret = k_msgq_put(&async_queue, (uint8_t *)(&recv_frame), K_NO_WAIT);
		}

		if (ret != 0) {
			err = URPC_QUE_FULL;
		}
	} while(0);

	if(err) {
		if(rpc_cb->endpoints[chn].handles[0].handler) {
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

	if(!ret) {
		urpc_recv((urpc_stub*)stub, URPC_CONN_SERVER, &recv_frame);
	}
	return ret;
}

int8_t urpc_send_sync_server(urpc_server_stub* stub, urpc_frame* frame)
{
	int8_t err;

	//session_id should be the same as request, do not change it in frame
	frame->header.flags = URPC_FLAG_NOERR | URPC_FLAG_RESPONSE | URPC_FLAG_SYNC;
	err = urpc_send_check(rpc_cb, frame);
	if(err) {
		return err;
	}

    return urpc_send((urpc_stub*)stub, URPC_CONN_SERVER, frame);
}

int8_t urpc_send_async_server(urpc_server_stub* stub, urpc_frame* frame)
{
	int8_t err;

	frame->header.session = ++session_id;
	frame->header.flags = URPC_FLAG_NOERR | URPC_FLAG_RESPONSE | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if(err) {
		return err;
	}

    return urpc_send((urpc_stub*)stub, URPC_CONN_SERVER, frame);
}

int8_t urpc_push_event_server(urpc_server_stub* stub, urpc_frame* frame)
{
	int8_t err;

	frame->header.session = ++session_id;
	frame->header.flags = URPC_FLAG_PUSH | URPC_FLAG_RESPONSE | URPC_FLAG_ASYNC;
	err = urpc_send_check(rpc_cb, frame);
	if(err) {
		return err;
	}

    return urpc_send((urpc_stub*)stub, URPC_CONN_SERVER, frame);
}

int8_t urpc_init_server(urpc_server_stub* stub, urpc_cb *ctrl_block)
{
	static K_THREAD_STACK_DEFINE(sync_stack, URPC_SERVER_STACK_SIZE);
	static K_THREAD_STACK_DEFINE(async_stack, URPC_SERVER_STACK_SIZE);
	static struct k_thread sync_thread;
	static struct k_thread async_thread;
	// static StackType_t xStack[URPC_SERVER_STACK_SIZE], xStack_a[URPC_SERVER_STACK_SIZE];
	// static StaticTask_t xTaskBuffer, xTaskBuffer_a;
	server_state = URPC_STATE_RESET;
	if(urpc_init(ctrl_block)) {
		return URPC_ERROR;
	}
	rpc_cb = ctrl_block;
	static char async_queue_buf[URPC_ASYNC_QSIZE * sizeof(urpc_frame)];
	k_msgq_init(&async_queue, async_queue_buf, sizeof(urpc_frame), URPC_ASYNC_QSIZE);
	static char sync_queue_buf[URPC_SYNC_QSIZE * sizeof(urpc_frame)];
	k_msgq_init(&sync_queue, sync_queue_buf, sizeof(urpc_frame), URPC_SYNC_QSIZE);
	// async_queue = xQueueCreate(URPC_ASYNC_QSIZE, sizeof(urpc_frame));
	// sync_queue = xQueueCreate(URPC_SYNC_QSIZE, sizeof(urpc_frame));

//	xTaskCreate(urpc_sync_task_server, "rpc_sync_serv", 2048, NULL, 23, NULL);
//	xTaskCreate(urpc_async_task_server, "rpc_async_serv", 2048, NULL, 24, NULL);
	// xTaskCreateStatic(urpc_sync_task_server, "rpc_sync_serv",
	// 		URPC_SERVER_STACK_SIZE, stub, 23, xStack, &xTaskBuffer);
	// xTaskCreateStatic(urpc_async_task_server, "rpc_async_serv",
	// 		URPC_SERVER_STACK_SIZE, stub, 24, xStack_a, &xTaskBuffer_a);
	k_thread_create(&sync_thread, sync_stack, K_THREAD_STACK_SIZEOF(sync_stack),
					urpc_sync_task_server, stub, NULL, NULL,
					5, 0, K_NO_WAIT);
	k_thread_create(&async_thread, async_stack, K_THREAD_STACK_SIZEOF(async_stack),
					urpc_async_task_server, stub, NULL, NULL,
					6, 0, K_NO_WAIT);

	urpc_recv((urpc_stub*)stub, URPC_CONN_SERVER, &recv_frame);
	server_state = URPC_STATE_IDLE;

    return stub->init_server((urpc_server*)NULL, ctrl_block->endpoints);
}
