#ifndef LSF_CLIENT_OS_PORT_INTERNAL_H
#define LSF_CLIENT_OS_PORT_INTERNAL_H

#ifdef __has_include
#if __has_include("lsf_os_port.h")
#include "lsf_os_port.h"
#endif
#else
#ifdef LSF_CLIENT_OS_PORT_H
#include LSF_CLIENT_OS_PORT_H
#endif
#endif

// xQueue port
#ifndef QueueHandle_t
typedef void *QueueHandle_t
#endif

#ifndef xQueueCreate
#define xQueueCreate(length, item_size) printk("xQueueCreate not defined\n")
#endif

#ifndef xQueueReceive
#define xQueueReceive(handle, msg, delay) printk("xQueueReceive not defined\n")
#endif

#ifndef xQueueSend
#define xQueueSend(handle, msg, delay) printk("xQueueSend not defined\n")
#endif

#ifndef xQueueSendToBack
#define xQueueSendToBack(handle, msg, delay) printk("xQueueSendToBack not defined\n")
#endif


#endif