#ifndef URPC_OS_PORT_H
#define URPC_OS_PORT_H

#include "csk6_cm33/include/cache.h"

#include "os_common.h"

#define urpc_max_delay ( TickType_t )					0xffffffffUL

#define urpc_task_true   (1)
#define urpc_task_false   (0)

#define urpc_task_pass   (urpc_task_true)
#define urpc_task_fail   (urpc_task_false)

#include "csk_os_thread.h"

// urpc client port
#define urpc_task_delay(delay) k_msleep(delay)
#define urpc_task_enter_critcal() \
    int __irq_key = irq_lock()

#define urpc_task_exit_critcal()  \
    irq_unlock(__irq_key)
#define urpc_task_get_current_handle() xTaskGetCurrentTaskHandle()
#define urpc_stack_t StackType_t
#define urpc_static_task_t StaticTask_t
#define urpc_task_create_static xTaskCreateStatic

#include "csk_os_semaphore.h"

// urpc client port
#define urpc_sem_t SemaphoreHandle_t
#define urpc_sem_create_mutex() xSemaphoreCreateMutex()
#define urpc_sem_create_counting(max_count, init_count) xSemaphoreCreateCounting(max_count, init_count)
#define urpc_sem_take(handle, delay) xSemaphoreTake(handle, delay)
#define urpc_sem_take_from_isr(handle, delay) xSemaphoreTakeFromISR(handle, delay)
#define urpc_sem_give(handle) xSemaphoreGive(handle)
#define urpc_sem_get_count(handle) uxSemaphoreGetCount(handle)
#define urpc_sem_giveFromISR(xSemaphore, pxHigherPriorityTaskWoken)    xSemaphoreGive(xSemaphore)

#include "csk_os_queue.h"

// to urpc client
#define urpc_queue_create(length, item_size) xQueueCreate(length, item_size)
#define urpc_queue_reset(handle) xQueueReset(handle)
#define urpc_queue_receive(handle, msg, delay) xQueueReceive(handle, msg, delay)
#define urpc_queue_send(handle, item, delay) xQueueSend(handle, item, delay)
#define urpc_queue_is_full_from_isr(handle) xQueueIsQueueFullFromISR(handle)
#define urpc_queue_messages_waiting_from_isr(handle) uxQueueMessagesWaitingFromISR(handle)
#define urpc_queue_send_from_isr(handle, item, delay) xQueueSendFromISR(handle, item, delay)
#define urpc_queue_send_to_back( xQueue, pvItemToQueue, xTicksToWait )     urpc_queue_send(xQueue, pvItemToQueue, xTicksToWait)

#include "csk_os_timer.h"

// urpc client port
#define urpc_systick_time() k_cycle_get_32()

#endif