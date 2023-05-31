#ifndef LSF_OS_PORT_H
#define LSF_OS_PORT_H

#include "csk6_cm33/include/cache.h"

#include "os_common.h"

#define lsf_max_delay ( TickType_t )					0xffffffffUL

#define lsf_task_true   (1)
#define lsf_task_false   (0)

#define lsf_task_pass   (lsf_task_true)
#define lsf_task_fail   (lsf_task_false)

#include "csk_os_thread.h"

// lsf client port
#define lsf_task_delay(delay) k_msleep(delay)
#define lsf_task_enter_critcal() \
    int __irq_key = irq_lock()

#define lsf_task_exit_critcal()  \
    irq_unlock(__irq_key)
#define lsf_task_get_current_handle() xTaskGetCurrentTaskHandle()
#define lsf_stack_t StackType_t
#define lsf_static_task_t StaticTask_t
#define lsf_task_create xTaskCreate
#define lsf_task_create_static xTaskCreateStatic

#include "csk_os_semaphore.h"

// lsf client port
#define lsf_sem_t SemaphoreHandle_t
#define lsf_sem_create_mutex() xSemaphoreCreateMutex()
#define lsf_sem_create_counting(max_count, init_count) xSemaphoreCreateCounting(max_count, init_count)
#define lsf_sem_take(handle, delay) xSemaphoreTake(handle, delay)
#define lsf_sem_take_from_isr(handle, delay) xSemaphoreTakeFromISR(handle, delay)
#define lsf_sem_give(handle) xSemaphoreGive(handle)
#define lsf_sem_get_count(handle) uxSemaphoreGetCount(handle)
#define lsf_sem_giveFromISR(xSemaphore, pxHigherPriorityTaskWoken)    xSemaphoreGive(xSemaphore)

#include "csk_os_queue.h"

// to lsf client
#define lsf_queue_create(length, item_size) xQueueCreate(length, item_size)
#define lsf_queue_reset(handle) xQueueReset(handle)
#define lsf_queue_receive(handle, msg, delay) xQueueReceive(handle, msg, delay)
#define lsf_queue_send(handle, item, delay) xQueueSend(handle, item, delay)
#define lsf_queue_is_full_from_isr(handle) xQueueIsQueueFullFromISR(handle)
#define lsf_queue_messages_waiting_from_isr(handle) uxQueueMessagesWaitingFromISR(handle)
#define lsf_queue_send_from_isr(handle, item, delay) xQueueSendFromISR(handle, item, delay)
#define lsf_queue_send_to_back( xQueue, pvItemToQueue, xTicksToWait )     lsf_queue_send(xQueue, pvItemToQueue, xTicksToWait)

#include "csk_os_timer.h"

// lsf client port
#define lsf_systick_time() k_cycle_get_32()

#endif