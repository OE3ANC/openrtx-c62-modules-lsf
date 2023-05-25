# LSF 通讯框架客户端实现

本框架实现了基于 URPC 的核间通讯协议。其中包含了 **核间属性** 与 **流式传输** 两种主要方式。

## 如何接入

### 1. 编译配置引入 `src/` 目录下的 C 源码

### 2. 编译 app 时，引入 `include/` 目录下的头文件

`include/` 目录下文件较多，但主要需要关注的是 `ic_stream.h` 与 `lsf.h` 。

### 3. 系统适配

由于本实现旨在抽象出系统无关层，以便于适配更多地 RTOS 系统，因此，你需要将本框架所需的 RTOS 接口适配为你实际使用的 API 。

下面以 freeRTOS 为例。新建一个 `lsf_os_port.h` ，内容如下

```c
#ifndef LSF_CLIENT_OS_PORT_H
#define LSF_CLIENT_OS_PORT_H

// base

typedef BaseType_t lsf_base_type;
#define lsf_max_delay portMAXDELAY

// queue port

typedef QueueHandle_t lsf_queue_t;

#define lsf_queue_create(length, item_size) xQueueCreate(length, item_size)
#define lsf_queue_reset(handle) xQueueReset(handle)
#define lsf_queue_receive(handle, msg, delay) xQueueReceive(handle, msg, delay)
#define lsf_queue_send(handle, msg, delay) xQueueSend(handle, msg, delay)
#define lsf_queue_send_from_isr(handle, msg, delay) xQueueReceiveFromISR(handle, msg, delay)
#define lsf_queue_is_full_from_isr(handle) xQueueIsQueueFullFromISR(handle)
#define lsf_queue_messages_waiting_from_isr(handle) uxQueueMessagesWaitingFromISR(handle)
#define lsf_queue_send_to_back(handle, msg, delay) xQueueSendToBack(handle, msg, delay)

// task port
#define lsf_task_create_static(function, name, stack_depth, params, priority, stack_buf, task_buf) xTaskCreateStatic(function, name, stack_depth, params, priority, stack_buf, task_buf)

// timeout as ms
#define lsf_task_delay(timeout) vTaskDelay(pdMS_TO_TICKS(timeout))

#define lsf_task_false      pdFALSE
#define lsf_task_true       pdTRUE
#define lsf_task_pass       pdPASS
#define lsf_task_fail       pdFAIL

#define lsf_task_get_current_handle() xTaskGetCurrentTaskHandle()

#define lsf_task_enter_critcal() taskENTER_CRITICAL()
#define lsf_task_exit_critcal() taskEXIT_CRITICAL()

// time port
#ifndef lsf_systick_time
// uint32_t
#define lsf_systick_time() printk("lsf_systick_time not defined\n")
#endif

// semaphore port
typedef SemaphoreHandle_t lsf_sem_t;

#define lsf_sem_create_mutex() xSemaphoreCreateMutex()
#define lsf_sem_create_counting(max_count, init_count) xSemaphoreCreateCounting(max_count, init_count)
#define lsf_sem_take(max_count, init_count) xSemaphoreTake(max_count, init_count)
#define lsf_sem_give(handle) xSemaphoreGive(handle)
#define lsf_sem_take_from_isr(handle) xSemaphoreTakeFromISR(handle)
#define lsf_sem_get_count(handle) uxSemaphoreGetCount(handle)

// stack port
#define lsf_stack_t StackType_t
#define lsf_static_task_t StaticTask_t

#endif
```

编译时指定配置，引用到此头文件的绝对路径，例如

```cmake
target_compile_definitions(${YOUR_TARGET} PRIVATE LSF_CLIENT_OS_PORT_PATH=${CMAKE_CURRENT_LIST_DIR}/os/lsf_os_port.h)
```