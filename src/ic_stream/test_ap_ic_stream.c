#include "ic_stream.h"
#include "ic_proxy.h"
#include "rpc_client.h"

#include "cache.h"
#include "venus_log.h"
#include "app_utils.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <setjmp.h>
#include <string.h>
#include <assert.h>


/*------------------------------private define------------------------------------*/
#define CMN_SYSCTRL_AP_CTRL1        *(uint32_t*)(0x46000000+0x14)
//total 384K Bytes, each bank 64K Bytes, 64K*6 = 384K
#define SHAREMEMORY_BANK0_REMAP     1<<0
#define SHAREMEMORY_BANK1_REMAP     1<<1
#define SHAREMEMORY_BANK2_REMAP     1<<2
#define SHAREMEMORY_BANK3_REMAP     1<<3
#define SHAREMEMORY_BANK4_REMAP     1<<4
#define SHAREMEMORY_BANK5_REMAP     1<<5
#define SHAREMEMORY_ALLBANK_REMAP   0x3F

#define AP_RAM_TEST_CYCLE       9

//320KB
#define AP_SYS_RAM_SIZE         0x00050000
//64KB
#define AP_SYS_RAM_BANK_SIZE    0x00010000
#define AP_SYS_RAM_START        0x20080000
#define AP_SYS_RAM_END          (AP_SYS_RAM_START+AP_SYS_RAM_SIZE)

#define TRUE    1
#define FALSE   0

#define M32(addr)       (*(uint32_t*)(addr))
#define M16(addr)       (*(uint16_t*)(addr))
#define M8(addr)        (*(uint8_t*)(addr))

#define RAMFCALL(func, ...)   {uint8_t (* volatile fptr)() =  (uint8_t (* volatile)())func; fptr(__VA_ARGS__);}
typedef uint8_t (*ramfun)();

// TEST \-------------------------------------------------------
// 16bit/sample, 1 channel, 160 sample/frame, 30 frames
// #define STREAM_CELL_SIZE        2       // bytes
// #define STREAM_CHANNELS         1
#define STREAM_FRAME_SIZE       160     // samples/frame
// #define STREAM_FRAMES           30     // frame总数
// #define STREAM_BUF_BYTES        (STREAM_CELL_SIZE*STREAM_CHANNELS*STREAM_FRAME_SIZE*STREAM_FRAMES)

// TEST\------------------------------------------------------------
/*
设置发送的数据帧符合递增规律
    计数, 序号为1起始, 该帧中的数据就是帧序号, 比如全1, 全2...
    对数据帧的每一个sample, ="帧序号"
*/
void TEST_setup_frame(uint16_t *pFrame)
{
    static uint16_t frame_seq = 0; // 帧序号

    // 第1帧序号为1, 其数据也全是1
    ++frame_seq;

    for (int i = 0; i < STREAM_FRAME_SIZE; ++i) {
        pFrame[i] = frame_seq;
    }

//    CLOGD("data[%d] at %p: %d %d\r\n", frame_seq, pFrame, pFrame[0], pFrame[STREAM_FRAME_SIZE-1]);
}

/*
检查收到的数据帧是不是符合递增规律
    计数, 序号为1起始, 该帧中的数据就是帧序号, 比如全1, 全2...
    对数据帧的每一个sample, 检查其是否全"帧序号"
    是, 则继续检查; 不是, 则ASSERT.
*/
void TEST_check_frame(uint16_t *pFrame)
{
    static uint16_t frame_seq = 0; // 帧序号

    // 第1帧序号为1, 其数据也预期全是1
    ++frame_seq;

    for (int i = 0; i < STREAM_FRAME_SIZE; ++i) {
        if (pFrame[i] != frame_seq) {
            CLOGD("check data error\r\n");
            APP_ASSERT(false);
        }
    }

//    CLOGD("data[%d] at %p: %d %d\r\n", frame_seq, pFrame, pFrame[0], pFrame[STREAM_FRAME_SIZE-1]);
}

// \unittest_icstream_producer---------------------------------------

ICStream *g_ic_stream_0;
void *p_stream_frame_0;

// id 0, producer
ICStream icStream_0;

extern int urpc_recv_notify_client_count;
extern int urpc_recv_notify_client_error;

static void
unittest_icstream_producer(void *param)
{
    (void) param;

    int ret;

    // 此时server端的ICStream对象已就绪
    g_ic_stream_0 = IC_Proxy_getRemoteICStream(& icStream_0, 0);

    // 对象级的核间同步, 以确认对端已经就绪.
    ICStream_Producer_syncWithConsumer(g_ic_stream_0);

    urpc_recv_notify_client_count = 0;
    urpc_recv_notify_client_error = 0;

    int log_counter = 0;

    // 持续产生数据流, 暂定只能按帧
    for(;;) {

        if (0 == log_counter % 1000) {
            CLOGD("producer: %d\r\n", log_counter);
        }
        ++log_counter;

        // 获取最新的共享状态
        ICStream_Producer_fetchRemote(g_ic_stream_0);

        // 先检查是否有空帧
        if (ICStream_Producer_isFull(g_ic_stream_0)) {
            // 等待空帧出现, 如果已经有, 则立即返回, 否则阻塞等待让出调度
            ICStream_Producer_waitFrame(g_ic_stream_0);

            // 再获取最新的共享状态
            ICStream_Producer_fetchRemote(g_ic_stream_0);
        }
        else {
            // 就算内存先看见指针更新, 还是要等对端通知, 以保持流程同步
            ICStream_Producer_waitFrame(g_ic_stream_0);
        }
        // 失败则返回出错码, 无关远程
        ret = ICStream_Producer_acquireFrame(g_ic_stream_0, & p_stream_frame_0);
        APP_ASSERT(IC_OK == ret);

        // 设置发送的数据帧符合递增规律
        TEST_setup_frame((uint16_t *) p_stream_frame_0);

        // 模拟数据帧耗时操作, 1ms
        // vTaskDelay(pdMS_TO_TICKS(10));

        // 失败则返回出错码, 无关远程
        ret = ICStream_Producer_releaseFrame(g_ic_stream_0, p_stream_frame_0);
        APP_ASSERT(IC_OK == ret);

        // 发布最新状态至共享, 通信机制出错码
        ret = ICStream_Producer_commitRemote(g_ic_stream_0);
        APP_ASSERT(IC_OK == ret);
    }
}

// \unittest_icstream_consumer---------------------------------------

ICStream *g_ic_stream_1;
void *p_stream_frame_1;

// id 0, producer
ICStream icStream_1;

static char cBuffer[1024];
static void
unittest_icstream_consumer(void *param)
{
    (void) param;

    int ret;

    // 此时server端的ICStream对象已就绪
    g_ic_stream_1 = IC_Proxy_getRemoteICStream(& icStream_1, 1);

    // 对象级的核间同步, 以确认对端已经就绪.
    ICStream_Consumer_syncWithProducer(g_ic_stream_1);

    int log_counter = 0;

    for(;;) {
        if (0 == log_counter % 1000) {
            CLOGD("consumer: %d\r\n", log_counter);
        }
        ++log_counter;

        // 获取最新的共享状态
        ICStream_Consumer_fetchRemote(g_ic_stream_1);

        // 先检查是否有数据帧
        if (ICStream_Consumer_isEmpty(g_ic_stream_1)) {
            // 等待数据帧出现, 如果已经有, 则立即返回, 否则阻塞等待让出调度
            // TODO: 通信机制出错码
            ICStream_Consumer_waitFrame(g_ic_stream_1);

            // 再获取最新的共享状态
            ICStream_Consumer_fetchRemote(g_ic_stream_1);
        }
        else {
            // 就算内存先看见指针更新, 还是要等对端通知, 以保持流程同步
            ICStream_Consumer_waitFrame(g_ic_stream_1);
        }
        // 失败则返回出错码, 无关远程
        ret = ICStream_Consumer_acquireFrame(g_ic_stream_1, & p_stream_frame_1);
        APP_ASSERT(IC_OK == ret);

        // 检查收到的数据帧是不是符合递增规律
        TEST_check_frame((uint16_t *) p_stream_frame_1);

        // 模拟数据帧耗时操作, 等1秒
        // TODO: 受限于底层rpc速率, 暂时慢速
        // vTaskDelay(pdMS_TO_TICKS(1000));

        // 失败则返回出错码, 无关远程
        ret = ICStream_Consumer_releaseFrame(g_ic_stream_1, p_stream_frame_1);
        APP_ASSERT(IC_OK == ret);

        // 发布最新状态至共享, 通信机制出错码
        ret = ICStream_Consumer_commitRemote(g_ic_stream_1);
        APP_ASSERT(IC_OK == ret);
    }
}

// \------------------------------------------------------------
void
boot_task(void *param)
{
    (void) param;

    int ret;

    // rpc初始化, 以便挂接handler, 不启动
    RPC_Client_init();

    // 初始化Proxy, 初始化内置rpc机制, 注册到rpc
    IC_Proxy_init();

    // rpc启动, 并与server同步
    RPC_Client_Start();

    BaseType_t result;

    result = xTaskCreate(unittest_icstream_producer,   /* The function that implements the task. */
                "producer",                 /* Text name for the task. */
                4096,                       /* Stack depth in words. */
                NULL,                       /* Task parameters. */
                10,                         /* Priority and mode (user in this case). */
                NULL                        /* Handle. */
                );
    APP_ASSERT(pdPASS == result);

    result = xTaskCreate(unittest_icstream_consumer,   /* The function that implements the task. */
                "consumer",                 /* Text name for the task. */
                4096,                       /* Stack depth in words. */
                NULL,                       /* Task parameters. */
                10,                         /* Priority and mode (user in this case). */
                NULL                        /* Handle. */
                );
    APP_ASSERT(pdPASS == result);

    vTaskSuspend(NULL);
}

// \------------------------------------------------------------

uint8_t AHB2RAM_Check(uint32_t startAddr, uint32_t size, uint32_t cycle, uint32_t *result)
{
    uint32_t count, writedat, readdat, tmpStartAddr;
    uint32_t randstart, cyclecnt;

    for(cyclecnt=0; cyclecnt<cycle; cyclecnt++)
    {
        //word write total 384K ram data
        //call lib function rand() in sram, using BLX, not BL
        ramfun callrand;
        callrand = (ramfun)rand;
        randstart = callrand();
        tmpStartAddr = startAddr;
        writedat = randstart;
        for(count=0; count<(size/4); count++){
            M32(tmpStartAddr) = writedat;
            tmpStartAddr += 4;
            writedat += 1;
        }

        //read and compare
        tmpStartAddr = startAddr;
        writedat = randstart;
        for(count=0; count<(size/4); count++){
            readdat = M32(tmpStartAddr);
            if(readdat != writedat){
                *result = 0;
                return FALSE;
            }
            tmpStartAddr += 4;
            writedat += 1;
        }

        //half word write total 384K ram data
        randstart = callrand()&0xFFFF;
        tmpStartAddr = startAddr;
        writedat = randstart;
        for(count=0; count<(size/2); count++){
            M16(tmpStartAddr) = (writedat&0xFFFF);
            tmpStartAddr += 2;
            writedat += 1;
        }

        //read and compare
        tmpStartAddr = startAddr;
        writedat = randstart;
        for(count=0; count<(size/2); count++){
            readdat = M16(tmpStartAddr);
            if(readdat != (writedat&0xFFFF)){
                *result = 0;
                return FALSE;
            }
            tmpStartAddr += 2;
            writedat += 1;
        }

        //byte write total 384K ram data
        randstart = callrand()&0xFF;
        tmpStartAddr = startAddr;
        writedat = randstart;
        for(count=0; count<(size/1); count++){
            M8(tmpStartAddr) = (writedat&0xFF);
            tmpStartAddr += 1;
            writedat += 1;
        }

        //read and compare
        tmpStartAddr = startAddr;
        writedat = randstart;
        for(count=0; count<(size/1); count++){
            readdat = M8(tmpStartAddr);
            if(readdat != (writedat&0xFF)){
                *result = 0;
                return FALSE;
            }
            tmpStartAddr += 1;
            writedat += 1;
        }
    }
    *result = 1;
    return TRUE;
}

void CP_64KShareMemBank_Check(void)
{
    //test code running in ROM
    uint32_t uiret = 0x0;
    uint32_t bankcnt = 0;
    // for(bankcnt=0; bankcnt<6; bankcnt++)
    bankcnt = 4;
    {
        // CMN_SYSCTRL_AP_CTRL1 &= ~SHAREMEMORY_ALLBANK_REMAP;
        CMN_SYSCTRL_AP_CTRL1 |= SHAREMEMORY_BANK0_REMAP << bankcnt;
        memset((void*)AP_SYS_RAM_START+AP_SYS_RAM_BANK_SIZE*bankcnt, 0x00, AP_SYS_RAM_BANK_SIZE);
        if(AHB2RAM_Check(AP_SYS_RAM_START+AP_SYS_RAM_BANK_SIZE*bankcnt, AP_SYS_RAM_BANK_SIZE, AP_RAM_TEST_CYCLE, &uiret) != 0){
            CLOGD("RAM running: CP 64K bank%d share memory is right\n",bankcnt);
            memset((void*)AP_SYS_RAM_START+AP_SYS_RAM_BANK_SIZE*bankcnt, 0x00, AP_SYS_RAM_BANK_SIZE);
        }
        else
        {
            CLOGD("RAM running: CP 64K bank0 share memory is wrong\n");
        }

        // clean & invalidate cache, 确保后续读取到的对象来自于对端写入的共享内存.
        dcache_invalidate_range((unsigned long) AP_SYS_RAM_START+AP_SYS_RAM_BANK_SIZE*bankcnt,
            (unsigned long) AP_SYS_RAM_START+AP_SYS_RAM_BANK_SIZE*bankcnt + AP_SYS_RAM_BANK_SIZE);
    }
}

#include "app_trace.h"
#include "systick.h"
#include "ClockManager.h"

#include "venus_ap.h"

int main (void)
{
    logInit(0, 115200);
    CLOGD("enter main\n");

    uint32_t prioGrouping = NVIC_GetPriorityGrouping();
    NVIC_SetPriorityGrouping(4UL);
    prioGrouping = NVIC_GetPriorityGrouping();

//    SysTick_Open(CRM_GetIpFreq(CRM_ApCoreClk)/100);

//    Trace_init();

//    write_syslog(12345, 54321);

    CP_64KShareMemBank_Check();

    BaseType_t result;

    result = xTaskCreate(boot_task,   /* The function that implements the task. */
                "boot_task",                 /* Text name for the task. */
                2048,                       /* Stack depth in words. */
                NULL,                       /* Task parameters. */
                10,                         /* Priority and mode (user in this case). */
                NULL                        /* Handle. */
            );
    APP_ASSERT(pdPASS == result);

    /* Start the scheduler. */
    vTaskStartScheduler();

    /* Will only get here if there was insufficient memory to create the idle
    task. */
    for( ;; );

    return 0;
}

QueueHandle_t xGlobalScopeCheckQueue = NULL;
#define configPRINT_SYSTEM_STATUS           3

void vApplicationTickHook( void )
{
    static uint32_t ulCallCount = 0;
    const uint32_t ulCallsBetweenSends = pdMS_TO_TICKS( 1000 );
    const uint32_t ulMessage = configPRINT_SYSTEM_STATUS;
    portBASE_TYPE xDummy;

    /* If configUSE_TICK_HOOK is set to 1 then this function will get called
    from each RTOS tick.  It is called from the tick interrupt and therefore
    will be executing in the privileged state. */

    ulCallCount++;

    /* Is it time to print out the pass/fail message again? */
    if( ulCallCount >= ulCallsBetweenSends )
    {
        ulCallCount = 0;

        /* Send a message to the check task to command it to check that all
        the tasks are still running then print out the status.

        This is running in an ISR so has to use the "FromISR" version of
        xQueueSend().  Because it is in an ISR it is running with privileges
        so can access xGlobalScopeCheckQueue directly. */
        xQueueSendFromISR( xGlobalScopeCheckQueue, &ulMessage, &xDummy );
    }
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
    /* If configCHECK_FOR_STACK_OVERFLOW is set to either 1 or 2 then this
    function will automatically get called if a task overflows its stack. */
    ( void ) pxTask;
    ( void ) pcTaskName;
    for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook( void )
{
    /* If configUSE_MALLOC_FAILED_HOOK is set to 1 then this function will
    be called automatically if a call to pvPortMalloc() fails.  pvPortMalloc()
    is called automatically when a task, queue or semaphore is created. */
    for( ;; );
}
/*-----------------------------------------------------------*/

/* configUSE_STATIC_ALLOCATION is set to 1, so the application must provide an
implementation of vApplicationGetIdleTaskMemory() to provide the memory that is
used by the Idle task. */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
/* If the buffers to be provided to the Idle task are declared inside this
function then they must be declared static - otherwise they will be allocated on
the stack and so not exists after this function exits. */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];

    /* Pass out a pointer to the StaticTask_t structure in which the Idle task's
    state will be stored. */
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;

    /* Pass out the array that will be used as the Idle task's stack. */
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;

    /* Pass out the size of the array pointed to by *ppxIdleTaskStackBuffer.
    Note that, as the array is necessarily of type StackType_t,
    configMINIMAL_STACK_SIZE is specified in words, not bytes. */
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}
/*-----------------------------------------------------------*/

/* configUSE_STATIC_ALLOCATION and configUSE_TIMERS are both set to 1, so the
application must provide an implementation of vApplicationGetTimerTaskMemory()
to provide the memory that is used by the Timer service task. */
void vApplicationGetTimerTaskMemory( StaticTask_t **ppxTimerTaskTCBBuffer, StackType_t **ppxTimerTaskStackBuffer, uint32_t *pulTimerTaskStackSize )
{
/* If the buffers to be provided to the Timer task are declared inside this
function then they must be declared static - otherwise they will be allocated on
the stack and so not exists after this function exits. */
static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[ configTIMER_TASK_STACK_DEPTH ];

    /* Pass out a pointer to the StaticTask_t structure in which the Timer
    task's state will be stored. */
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;

    /* Pass out the array that will be used as the Timer task's stack. */
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;

    /* Pass out the size of the array pointed to by *ppxTimerTaskStackBuffer.
    Note that, as the array is necessarily of type StackType_t,
    configMINIMAL_STACK_SIZE is specified in words, not bytes. */
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}
/*-----------------------------------------------------------*/
