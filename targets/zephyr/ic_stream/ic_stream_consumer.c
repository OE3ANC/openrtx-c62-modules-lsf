#include <zephyr/zephyr.h>

// 本模块
#include "ic_stream.h"

#include "ic_common.h"

// 其他模块
#include "urpc_api.h"
#include "rpc_client.h"
// #include "venus_log.h"

// #include "app_trace.h"

#include "hal/cache.h"

#include <cmsis_gcc.h>

// 标准库
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(ic_stream, CONFIG_LOG_DEFAULT_LEVEL);

#ifndef ARRSIZE
#define ARRSIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

// #include "app_trace.h"
// #include "xos_log.h"
// #include "sdkinc.h"

#undef xos_log_write
#define xos_log_write(param1, param2, param3)

//------------------------------------------------
int Producer_dataFramesIncrement_async_responser_Count = 0;
int ICStream_Producer_commitRemote_Count = 0;
int Producer_emptyFramesIncrement_push_responser_Count = 0;

int ICStream_Producer_waitFrame_entry = 0;
int ICStream_Producer_waitFrame_exit = 0;
int ICStream_Producer_releaseFrame_entry = 0;
int ICStream_Producer_releaseFrame_exit = 0;
int ICStream_Producer_commitRemote_entry = 0;
int ICStream_Producer_commitRemote_exit = 0;
int Producer_dataFramesIncrement_async_responser_entry = 0;
int Producer_dataFramesIncrement_async_responser_exit = 0;
//------------------------------------------------
#define INSIDE( m, x, M) ((m <= x) && (x < M))

// TODO: 与远程通信相关的操作似乎可以抽出在通信基类?

// \------------------------------------------------------------
// 类方法, 二次分发至对象

static bool _ICStreamClass_inited = false;

#define ICSTREAM_OBJS_NUM 6

// 类全体对象跟踪, 用于远程会话的管理, 会话ID用于索引对象
static ICStream *_ICStream_objs[ICSTREAM_OBJS_NUM];

static void _icstream_err_handle(urpc_frame* frame);

// 数据帧增加的push handler, ap<-cp.
static void _Consumer_dataFramesIncrement_push_responser(urpc_frame * frame);
// 空帧增加的async response handler, ap->cp再ap<-cp时.
static void _Consumer_emptyFramesIncrement_async_responser(urpc_frame * frame);

// 空帧增加push handler, ap<-cp.
static void _Producer_emptyFramesIncrement_push_responser(urpc_frame * frame);
// 数据帧增加async response handler, ap->cp再ap<-cp时.
static void _Producer_dataFramesIncrement_async_responser(urpc_frame * frame);

// consumer/producer共用ep2, 共享对象. rpc handler注册结构
// TODO: 第0项将改为预定的错误处理, 需要让出.
static urpc_handle _rpc_client_ep2_handles[] = {
        {_icstream_err_handle,
            URPC_FLAG_RESPONSE | URPC_FLAG_ASYNC, URPC_DESC("ep2_e")},

        {_Consumer_dataFramesIncrement_push_responser,
            URPC_FLAG_PUSH | URPC_FLAG_RESPONSE, URPC_DESC("ep2_0")},
        {_Consumer_emptyFramesIncrement_async_responser,
            URPC_FLAG_ASYNC | URPC_FLAG_RESPONSE, URPC_DESC("ep2_1")},

        {_Producer_emptyFramesIncrement_push_responser,
            URPC_FLAG_PUSH | URPC_FLAG_RESPONSE, URPC_DESC("ep2_2")},
        {_Producer_dataFramesIncrement_async_responser,
            URPC_FLAG_ASYNC | URPC_FLAG_RESPONSE, URPC_DESC("ep2_3")}
};

static int s_bug_counter = 0;

static void
_icstream_err_handle(urpc_frame* frame)
{
    s_bug_counter ++;

    LOG_DBG("%s:%d", __FUNCTION__, frame->header.magic);
}

//yingyang
extern void acapture_get_frame(uint32_t address, uint32_t len);
// static void c2a_producer_frames_push(urpc_frame *frame)
// {
// 	__unused int objID = frame->rpc.payload[9];
	
//     //LOGD("frame_addr = %p frame_size = %d",frame_addr,frame_size);
//     /* del@
// 	c2a_put_audio_frame(frame_addr,frame_size);
//      */
// #if CONFIG_GCL_RECORD
// 	uint32_t frame_addr = read_u32(&(frame->rpc.payload[0]));   // 读取Share地址. 参数定义: 起始0的uint32.
//     uint32_t frame_size = read_u32(&(frame->rpc.payload[4]));     // 读取: 小(bytes). 参数定义: 起始4的uint32.
//     acapture_get_frame(frame_addr, frame_size);
// #endif
// }

// static void c2a_empty_frames_push(urpc_frame *frame)
// {
// 	__unused int objID = frame->rpc.payload[9];
	
// 	__unused uint32_t frame_addr = read_u32(&(frame->rpc.payload[0]));   // 读取Share地址. 参数定义: 起始0的uint32.
//     __unused uint32_t frame_size = read_u32(&(frame->rpc.payload[4]));     // 读取: 小(bytes). 参数定义: 起始4的uint32.
//     //LOGD("frame_addr = %p frame_size = %d",frame_addr,frame_size);
//     /* del@
// 	c2a_release_audio_frame(frame_addr,frame_size);
//      */
// }

// \------------------------------------------------------------

// 实例的起始和大小都必须是cacheline对齐, 以免双核对同一cacheline的相邻变量不可控读写.

// TODO: 所有函数加assert

static int
_ICStream_Class_init(void)
{
    // 已经初始化过, 则忽略后续
    if (_ICStreamClass_inited) return 0;

    _ICStreamClass_inited = true;

    // TBD: 类全体对象跟踪, 用于远程会话的管理, 概念上应该放在ic_proxy统一记录.
    for (int i = 0; i < ICSTREAM_OBJS_NUM; ++i) {
        _ICStream_objs[i] = NULL;
    }

    // 初始化rpc client相关
    // 配置"核间stream服务"所需handler, 注册到rpc, 以便接收和发起远程调用.
    RPC_Client_eps[RPC_CLIENT_EP_2].handles = _rpc_client_ep2_handles;
    RPC_Client_eps[RPC_CLIENT_EP_2].handles_cnt =
        sizeof(_rpc_client_ep2_handles) / sizeof(urpc_handle);

    // static urpc_handle rpc_client_handles[] = {
    //         [0] = {.desc = URPC_DESC("ep5.0"), .flag = URPC_FLAG_ASYNC, .handler = _icstream_err_handle},
    //         [1] = {.desc = URPC_DESC("ep5.1"), .flag = URPC_FLAG_ASYNC, .handler = _Consumer_dataFramesIncrement_push_responser},
    //         [2] = {.desc = URPC_DESC("ep5.2"), .flag = URPC_FLAG_ASYNC, .handler = NULL},
    //         [3] = {.desc = URPC_DESC("ep5.3"), .flag = URPC_FLAG_ASYNC, .handler = _Producer_emptyFramesIncrement_push_responser},
    //         [4] = {.desc = URPC_DESC("ep5.4"), .flag = URPC_FLAG_ASYNC, .handler = NULL},
	// 		[5] = {.desc = URPC_DESC("ep5.5"), .flag = URPC_FLAG_ASYNC, .handler = c2a_producer_frames_push},
	// 		[6] = {.desc = URPC_DESC("ep5.6"), .flag = URPC_FLAG_ASYNC, .handler = c2a_empty_frames_push},
    // };
    // urpc_client_attach(RPC_CLIENT_EP_5, rpc_client_handles, ARRAY_SIZE(rpc_client_handles));

    return 0;
}

// consumer------------------------------------------------------------

// 类静态函数, 在反序列化时构造对象.
// 从对端对象的共享部分, 构建本端的完整对象
ICStream *
ICStreamCreator_createObj(ICStream *addr, int objID, struct ICStreamShare *remoteShare, int mode)
{
    // 先类初始化
    _ICStream_Class_init();

    ICStream *self = addr;

    struct ICStreamShare *share = remoteShare;
    if (share == NULL) return NULL;

    // TBD: 抽出: ICStream_ctor(addr, remoteShare, mode);
    self->ID = objID;
    self->mode = mode;
    self->share = share;

    ICStreamFifo *q = &(share->fifo);
    // LOG_DBG("size of ICStream: %d", sizeof(ICStream));
    // LOG_DBG("size of ICStreamFifo: %d at %p %p %p", sizeof(ICStreamFifo),
    //         &(q->head.r), &(q->tail.r), &(q->size));

    //\------------------------------------------------------------
    // 远程对象机制

    // 加入远程会话跟踪
    _ICStream_objs[objID] = self;

    if (ICSTREAM_MODE_CONSUMER == mode) {
        // 本端先放弃所有数据帧所有权, 后续接到对端通知时, 直接读取就是最新值
        // TODO: 确认head就是完全的ring buffer, 改为base更好?
        //      如有预置数据, head更好? 绕回要处理.
        unsigned long ap_head = (unsigned long) (q->head.l) + self->share->apAddrOffset;
        dcache_invalidate_range(ap_head,
                                ap_head + q->size);

        // 数据帧数信号量, 初始化0
        // TODO: 参数uxMaxCount足够大即可, 暂定1000, 不实际等于流的最大帧数.
        self->sema_consumerDataFrames = k_malloc(sizeof(struct k_sem));
        __ASSERT_NO_MSG(self->sema_consumerDataFrames);
        k_sem_init(self->sema_consumerDataFrames, 0, 1000);
    }
    else if (ICSTREAM_MODE_PRODUCER == mode) {
        // 空帧数信号量, 初始化为最大空帧数
        // TODO: 参数uxMaxCount足够大即可, 暂定1000, 不实际等于流的最大帧数.
        self->sema_producerEmptyFrames = k_malloc(sizeof(struct k_sem));
        __ASSERT_NO_MSG(self->sema_consumerDataFrames);
        k_sem_init(self->sema_producerEmptyFrames, self->share->frameCount_InternalBuf - 1, 1000);
    }

    return self;
}

// 暂时用不到, 非正式实现
int
ICStream_dtor(ICStream *self)
{
    return IC_OK;
}

int
ICStream_Consumer_fetchRemote(ICStream *self)
{
    ICStreamFifo *q = & (self->share->fifo);

    // 从内存更新write指针, read-only version
    // invalidate cache, q->tail独占IC_MAX_DCACHE_LINESIZE
    dcache_invalidate_range((unsigned long) &(q->tail.r),
                            ((unsigned long) &(q->tail.r)) + IC_DCACHELINE_ROUNDUP_SIZE(sizeof(void *)));

    // synchronization & memory barrier: read_acquire. full system, any-any = 15
    // TODO: 因为不确定dcache invalidate算load还是store, 保险起见. any-any.
    __DSB();

    // 后续读取的write指针将是共享内存中的最新值

    // read指针仍然使用本端cache的

    // TODO: 此时, 仅仅invalidate write指针所指额1帧可能不够, 可能对端的write指针跨越了多帧,
    // 则需要对这多帧都invalidate. 所以还是在consumer releaseFrame处invalidate 1帧稳妥.
    // 这样, 经由对端写入数据, 再轮转回来时, 自然是提前invalidate过的.

    // 后续看见的数据是对端最新产生的.

    return IC_OK;
}

bool ICStream_Consumer_isEmpty(ICStream *self)
{
    struct ICStreamShare *share = self->share;

    // 可用总空间(非连续)的大小
    int nAvailDataFifoUnit = fifo_len(&(share->fifo));

    // 可用总空间(非连续)至少够1帧
    if (nAvailDataFifoUnit >= (share->out_fifoUnitCount)) {
        // 确认是连续空间
        int availContDataFifoUnit = fifo_lused(&(share->fifo));
        __ASSERT_NO_MSG(availContDataFifoUnit >= (share->out_fifoUnitCount));

        xos_log_write(Consumer_isEmpty,
                      (uint32_t) 0,
                      (uint32_t) nAvailDataFifoUnit/(share->out_fifoUnitCount));

        // 则isEmpty不成立
        return false;
    }

    // LOG_DBG("Consumer_isEmpty: %d r %d head: %p tail: %p", nAvailDataFifoUnit/(share->out_fifoUnitCount),
    //     nAvailDataFifoUnit % (share->out_fifoUnitCount), share->fifo.head.l, share->fifo.tail.r);

    xos_log_write(Consumer_isEmpty,
                  (uint32_t) 1,
                  (uint32_t) nAvailDataFifoUnit/(share->out_fifoUnitCount));

    // 可用总空间少于1 frame, 则isEmpty成立
    return true;
}

// 运行于: app线程. 由远端经由rpc handler唤醒
// 等待数据帧出现, 如果已经有数据帧, 则立即返回, 否则阻塞等待让出调度
int
ICStream_Consumer_waitFrame(ICStream *self)
{
    int ret;
    struct k_sem* sem = self->sema_consumerDataFrames;

    // 等待"数据帧数量" > 0
    ret = k_sem_take(sem, K_FOREVER);
    __ASSERT_NO_MSG(ret == 0);

    // xos_log_write(Consumer_waitFrame_Get,
    //          (uint32_t) sem,
    //          (uint32_t) uxSemaphoreGetCount(sem));

    // TODO: 恢复"数据帧数量", releaseFrame时维护计数. 待改进.
    k_sem_give(self->sema_consumerDataFrames);

    // xos_log_write(Consumer_waitFrame_Put,
    //          (uint32_t) sem,
    //          (uint32_t) uxSemaphoreGetCount(sem));

    return IC_OK;
}

int
ICStream_Consumer_acquireFrame(ICStream *self, void **out_frame)
{
    struct ICStreamShare *share = self->share;

    ICStreamFifo *q = & (share->fifo);
    int availContUnits = fifo_lused(q);
    
    if (availContUnits < (share->fifoUnitCountPerFrame)) {

        xos_log_write(Consumer_acquireFrame,
              (uint32_t) 0,
              (uint32_t) 0);

        // 不足1 frame, 则
        return IC_ERROR;
    }

    unsigned long ap_head = (unsigned long) (q->head.l) + self->share->apAddrOffset;
    *out_frame = (void *)(ap_head);

    // 可用总空间(非连续)的大小
    __unused int nAvailDataFifoUnit = fifo_len(&(share->fifo));
    // LOG_DBG("Consumer frames: %d r %d head: %p tail: %p", nAvailDataFifoUnit/(share->out_fifoUnitCount),
    //     nAvailDataFifoUnit % (share->out_fifoUnitCount), share->fifo.head.l, share->fifo.tail.l.r);

    xos_log_write(Consumer_acquireFrame,
                  (uint32_t) nAvailDataFifoUnit/(share->out_fifoUnitCount),
                  (uint32_t) 0);

    return IC_OK;
}

static uint32_t _emptyFrame;

int
ICStream_Consumer_releaseFrame(ICStream *self, void *in_frame)
{
    struct ICStreamShare *share = self->share;

    ICStreamFifo *q = &(share->fifo);

    unsigned long ap_head = (unsigned long) (q->head.l) + self->share->apAddrOffset;

    // 如果in_frame不是head.w, 则race condition发生了, __ASSERT_NO_MSG
    __ASSERT_NO_MSG(in_frame == (void *)ap_head); // l that they do own!!!

    // 本端放弃该数据帧所有权, 已用帧的数据区交给producer, 从本端cache invalidate.
    // 以避免, 当对端产生数据时, 本端cache意外flush到共享内存.
    // TODO: 单帧数据区起止/大小非cacheline对齐的影响?
    // TODO: 区别dma和cpu写入, 仅当cpu写入才需要. 用户自己做吧
    dcache_invalidate_range(ap_head,
                            ap_head + share->out_fifoUnitCount);

    // 空帧 记录
    _emptyFrame = (uint32_t) q->head.l;

    // synchronization & memory barrier: read_acquire. full system, any-any = 15
    // 延后至commitFrame进行

    // rotate fifo, 更新read指针
    fifo_drop(q, share->fifoUnitCountPerFrame);

    int ret;
    // 维护"数据帧数量", 数据帧数量 -= 1, 此处必然成功, 不会阻塞
    ret = k_sem_take(self->sema_consumerDataFrames, K_NO_WAIT);
    __ASSERT_NO_MSG(ret == 0);

    // SemaphoreHandle_t sem = self->sema_consumerDataFrames;
    // xos_log_write(Consumer_releaseFrame_TryGet,
    //          (uint32_t) sem,
    //          (uint32_t) uxSemaphoreGetCount(sem));

    return IC_OK;
}

int
ICStream_Consumer_commitRemote(ICStream *self)
{
    struct ICStreamShare *share = self->share;

    ICStreamFifo *q = &(share->fifo);

    // 确保: releaseFrame中的已用帧数据区, 已经通过invalidate放弃
    // synchronization barrier. full system, any-any = 15
    __DSB();

    // writeback dcache: read指针
    dcache_clean_range((unsigned long) &(q->head.l),
                       ((unsigned long) &(q->head.l)) + IC_DCACHELINE_ROUNDUP_SIZE(sizeof(void *)));

    // synchronization & memory barrier: write_release. full system, any-any = 15
    __DSB();

    // 通知server端
    // 通知的空帧增量不能被对端用作处理的次数, 比如emptyFramesIncrement=2,
    // 可能对端在wait_frame前已经处理了1帧, 共享内存中变量更新的原因, wait唤醒后,
    // 虽然emptyFramesIncrement=2, 但是再处理1帧即可.

    // LOG_DBG("%s\n", __FUNCTION__);

    urpc_frame buf;
    urpc_frame *frame = &buf;
    // 约定参数在: [0~3], uint32. 空帧增量 = 1; [9] = objID;
    // GET_UINT32(& (frame->rpc.payload[0])) = 1;

    // 发送 空帧 指针
    write_u32((uint8_t *)(& (frame->rpc.payload[0])), _emptyFrame);

    frame->rpc.payload[9] = (uint8_t) self->ID;
    frame->header.eps = (( ap2cp_play_stream_id == self->ID) || ( cp2ap_record_stream_id == self->ID)) ? RPC_CLIENT_EP_5 : RPC_CLIENT_EP_2;
    frame->rpc.dst_id = 0+1;
    frame->rpc.src_id = 1+1;  // response handle id

    int8_t urpc_ret;
    do {
        urpc_ret = urpc_send_async_client(RPC_Client_stub, frame);
        if (URPC_SUCCESS != urpc_ret) {
            LOG_DBG("urpc_ret: %d\n", urpc_ret);
        }
    } while (URPC_SUCCESS != urpc_ret);
    // __ASSERT_NO_MSG(URPC_SUCCESS == urpc_ret, "ret: %d \n", urpc_ret);

    return IC_OK;
}

// app线程使用
int
ICStream_Consumer_syncWithProducer(ICStream *self)
{
    // consumer端同步时注册到对端producer的 "可用帧增加_push服务"
    // 对端的"push注册_handler"调用完毕即意味着同步完成
    urpc_frame buf;
    urpc_frame *frame = &buf;
    LOG_DBG("%s\n", __FUNCTION__);

    // 约定参数在: [0~4), uint32, ?; [9] = objID;
    write_u32((uint8_t *)(& (frame->rpc.payload[0])), 2);

    frame->rpc.payload[9] = (uint8_t) self->ID;

    frame->header.eps = (( ap2cp_play_stream_id == self->ID) || ( cp2ap_record_stream_id == self->ID)) ? RPC_CLIENT_EP_5 : RPC_CLIENT_EP_2;
    frame->rpc.dst_id = 1+1;
    frame->rpc.src_id = 0+1;  // response handle id

    int8_t urpc_ret = urpc_open_event_client(RPC_Client_stub, frame);
    __ASSERT(URPC_SUCCESS == urpc_ret, "ret: %d \n", urpc_ret);

    // 一般而言, 初始化过程, 然后再回复确认, 双方才可正式开始协作, 以免不同步
    // 但简单场景下, 暂时省略回复确认
    // RPC_阻塞发送(AP的确认);

    return IC_OK;
}

// 数据帧增加的push handler, ap<-cp, 接收RPC调用, 并通知给app任务上下文的流对象.
// 运行于: rpc后台task
// rpc类型: push.
static void
_Consumer_dataFramesIncrement_push_responser(urpc_frame * frame)
{
    (void) frame;

    // 读取: 增量数据帧数. 参数定义: [0~4) = ...; [9] = objID;
    __unused int increment = read_u32((uint8_t *)(& (frame->rpc.payload[0])));
    int objID = frame->rpc.payload[9];
    // LOG_DBG("%s: %d\n", __FUNCTION__, increment);

    // 唤醒"数据帧数量信号量"
    k_sem_give(_ICStream_objs[objID]->sema_consumerDataFrames);
    // 非mutex, holder不同也通过.

    // SemaphoreHandle_t sem = _ICStream_objs[objID]->sema_consumerDataFrames;
    // xos_log_write(DataFramesIncrement_handler_Put,
    //          (uint32_t) sem,
    //          (uint32_t) uxSemaphoreGetCount(sem));
}

// 空帧增加的async response handler, ap<-cp
// 运行于: rpc后台task
// rpc类型: async response.
static void
_Consumer_emptyFramesIncrement_async_responser(urpc_frame * frame)
{
    // 无实际操作

    (void) frame;

    // LOG_DBG("%s\n", __FUNCTION__);
}

// producer------------------------------------------------------------
// #undef LOG_DBG
// #define LOG_DBG

int
ICStream_Producer_fetchRemote(ICStream *self)
{
    ICStreamFifo *q = & (self->share->fifo);

    // 从内存更新read指针, read-only version
    // invalidate cache
    dcache_invalidate_range((unsigned long) &(q->head.r),
                            ((unsigned long) &(q->head.r)) + IC_DCACHELINE_ROUNDUP_SIZE(sizeof(void *)));

    // synchronization & memory barrier: read_acquire. full system, any-any = 15
    // TODO: 因为不确定dcache invalidate算load还是store, 保险起见. any-any.
    __DSB();

    // 后续读取的read指针将是共享内存中的最新值

    // write指针仍然使用本端cache的

    // 空帧的数据区不管, 对端已经交出所有权, 本端产生数据后flush至内存.
    // TODO: 要根据数据由dma或cpu产生, 也要从cache invalidate, 否则出错.

    return IC_OK;
}

bool
ICStream_Producer_isFull(ICStream *self)
{
    struct ICStreamShare *share = self->share;

    int nAvailEmptyFifoUnit = fifo_avail(&(share->fifo));
    // LOG_DBG("Producer frames: %d r %d head: %p tail: %p", nAvailEmptyFifoUnit/(share->in_fifoUnitCount),
    //         nAvailEmptyFifoUnit % (share->in_fifoUnitCount), share->fifo.head.r, share->fifo.tail.l.l);

    // 可用总空间(非连续)至少够1帧
    if (nAvailEmptyFifoUnit >= (share->in_fifoUnitCount)) {
        // 确认是连续空间
        int nContEmptySlots = fifo_lavail(&(share->fifo));
        __ASSERT_NO_MSG(nContEmptySlots >= (share->in_fifoUnitCount));

        xos_log_write(Producer_isFull,
                      (uint32_t) 0,
                      (uint32_t) nAvailEmptyFifoUnit/(share->in_fifoUnitCount));

        // 则isFull不成立
        return false;
    }

    xos_log_write(Producer_isFull,
                  (uint32_t) 1,
                  (uint32_t) nAvailEmptyFifoUnit/(share->in_fifoUnitCount));

    // 可用总空间少于1 frame, 则isFull成立
    return true;
}

// 运行于: app线程. 由远端经由rpc handler唤醒
// 等待数据帧出现, 如果已经有数据帧, 则立即返回, 否则阻塞等待让出调度
int
ICStream_Producer_waitFrame(ICStream *self)
{
    int ret;

    ++ICStream_Producer_waitFrame_entry;

    // struct k_sem* sem = self->sema_producerEmptyFrames;
    // SemaphoreHandle_t sem = self->sema_producerEmptyFrames;

    // 等待"空帧数量" > 0
    ret = k_sem_take(self->sema_producerEmptyFrames, K_FOREVER);
    __ASSERT_NO_MSG(ret == 0);

    // xos_log_write(Producer_waitFrame_Take,
    //          (uint32_t) sem,
    //          (uint32_t) uxSemaphoreGetCount(sem));

    // TODO: 回复"空帧数量", releaseFrame时维护计数. 待改进.
    k_sem_give(self->sema_producerEmptyFrames);

    // xos_log_write(Producer_waitFrame_Give,
    //              (uint32_t) sem,
    //              (uint32_t) uxSemaphoreGetCount(sem));

    ++ICStream_Producer_waitFrame_exit;

    return IC_OK;
}

int
ICStream_Producer_acquireFrame(ICStream *self, void **out_frame)
{
    struct ICStreamShare *share = self->share;

    // TODO: ringbuf必须为frame整数倍
    ICStreamFifo *q = &(share->fifo);
    int nContEmptySlots = fifo_lavail(q);

    if (nContEmptySlots < (share->fifoUnitCountPerFrame)) {

        xos_log_write(Producer_acquireFrame,
              (uint32_t) 0,
              (uint32_t) 0);

        return IC_ERROR;
    }

    unsigned long ap_tail = (unsigned long) (q->tail.l) + self->share->apAddrOffset;
    *out_frame = (void *) (ap_tail);

    xos_log_write(Producer_acquireFrame,
              (uint32_t) nContEmptySlots/(share->in_fifoUnitCount),
              (uint32_t) 0);

    return IC_OK;
}

int
ICStream_Producer_releaseFrame(ICStream *self, void *in_frame)
{
    // TODO: check params
    ++ICStream_Producer_releaseFrame_entry;

    // SemaphoreHandle_t sem = self->sema_producerEmptyFrames;

    struct ICStreamShare *share = self->share;

    ICStreamFifo *q = &(share->fifo);

    // 如果in_frame不是tail.l, 则race condition发生了, __ASSERT_NO_MSG
    unsigned long ap_tail = (unsigned long) (q->tail.l) + self->share->apAddrOffset;
    __ASSERT_NO_MSG(in_frame == (void *)ap_tail); // that they do own!!!

    // writeback dcache: 新帧的数据, 就是write指针所指. 单位: bytes
    // TODO: 区别dma和cpu写入, 仅当cpu写入才需要.
    // TODO: 每个单帧刷出, 似乎比较粗暴, 待改进.
    dcache_clean_range(ap_tail,
                       ap_tail + share->in_fifoUnitCount);

    int requestedUnits = share->fifoUnitCountPerFrame;
    fifo_swallow_slots (q, requestedUnits);

    int ret;
    // 维护"空帧数量", 空帧数量 -= 1, 此处必然成功, 不会阻塞
    ret = k_sem_take(self->sema_producerEmptyFrames, K_FOREVER);
    __ASSERT_NO_MSG(ret == 0);
    // ret = xSemaphoreTake(self->sema_producerEmptyFrames, portMAX_DELAY);

    // xos_log_write(Producer_releaseFrame_Take,
    //      (uint32_t) sem,
    //      (uint32_t) uxSemaphoreGetCount(sem));

    // __ASSERT_NO_MSG(pdPASS == ret);

    ++ICStream_Producer_releaseFrame_exit;

    return IC_OK;
}

int
ICStream_Producer_commitRemote(ICStream *self)
{
    ++ICStream_Producer_commitRemote_entry;

    struct ICStreamShare *share = self->share;

    ICStreamFifo *q = &(share->fifo);

    // 确保: releaseFrame中的新数据帧, 已经刷出cache
    // memory barrier: write_release
    // synchronization barrier. full system, any-any = 15
    __DSB();

    // writeback dcache: write指针
    dcache_clean_range((unsigned long) &(q->tail.l),
                       ((unsigned long) &(q->tail.l)) + IC_DCACHELINE_ROUNDUP_SIZE(sizeof(void *)));

    // synchronization & memory barrier: write_release. full system, any-any = 15
    __DSB();

    // 通知server端
    // 通知的 数据帧增量 不能被对端用作处理的次数, 比如dataFramesIncrement=2,
    // 可能对端在wait_frame前已经处理了1帧, 共享内存中变量更新的原因, wait唤醒后,
    // 虽然dataFramesIncrement=2, 但是再处理1帧即可.

    // LOG_DBG("%s\n", __FUNCTION__);

    urpc_frame buf;
    urpc_frame *frame = & buf;
    // 约定参数在: [0~4) = uint32, 数据帧增量 = 1; [9] = objID;
    write_u32((uint8_t *)(& (frame->rpc.payload[0])), 1);

    frame->rpc.payload[9] = (uint8_t) self->ID;

    frame->header.eps = (( ap2cp_play_stream_id == self->ID) || ( cp2ap_record_stream_id == self->ID)) ? RPC_CLIENT_EP_5 : RPC_CLIENT_EP_2;
    frame->rpc.dst_id = 2+1;
    frame->rpc.src_id = 3+1;  // response handle id

    int8_t urpc_ret;
    do {
        urpc_ret = urpc_send_async_client(RPC_Client_stub, frame);
        if (URPC_SUCCESS != urpc_ret) {
            LOG_DBG("urpc_ret: %d\n", urpc_ret);
        }
    } while (URPC_SUCCESS != urpc_ret);
    // __ASSERT_NO_MSG(URPC_SUCCESS == urpc_ret, "ret: %d \n", urpc_ret);

    ++ICStream_Producer_commitRemote_Count;

    ++ICStream_Producer_commitRemote_exit;

    return IC_OK;
}

// app线程使用
int
ICStream_Producer_syncWithConsumer(ICStream *self)
{
    // producer端同步时注册到对端consumer的 "空帧增加_push服务"
    // 对端的"push注册_handler"调用完毕即意味着同步完成
    urpc_frame buf;
    urpc_frame *frame = &buf;
    LOG_DBG("%s", __FUNCTION__);

    // 约定参数在: [0~4) = uint32, ?; [9] = objID;
    write_u32((uint8_t *)(& (frame->rpc.payload[0])), 2);
    frame->rpc.payload[9] = (uint8_t) self->ID;

    frame->header.eps = (( ap2cp_play_stream_id == self->ID) || ( cp2ap_record_stream_id == self->ID)) ? RPC_CLIENT_EP_5 : RPC_CLIENT_EP_2;
    frame->rpc.dst_id = 3+1;
    frame->rpc.src_id = 2+1;  // response handle id

    int8_t urpc_ret = urpc_open_event_client(RPC_Client_stub, frame);
    __ASSERT(URPC_SUCCESS == urpc_ret, "ret: %d \n", urpc_ret);

    // 一般而言, 初始化过程, 然后再回复确认, 双方才可正式开始协作, 以免不同步
    // 但简单场景下, 暂时省略回复确认
    // RPC_阻塞发送(AP的确认);

    return IC_OK;
}

// 空帧增加push handler, ap<-cp, 接收RPC调用, 并通知给app任务上下文的流对象.
// 运行于: rpc后台task
// rpc类型: push.
static void
_Producer_emptyFramesIncrement_push_responser(urpc_frame * frame)
{
    (void) frame;

    ++Producer_dataFramesIncrement_async_responser_entry;

    // 读取: 增量空帧数. 参数定义: [0~4) = ...; [9] = objID;
    __unused int increment = read_u32((uint8_t *)(& (frame->rpc.payload[0])));
    int objID = frame->rpc.payload[9];
    // LOG_DBG("%s: %d\n", __FUNCTION__, increment);

    // 唤醒"空帧数量信号量"
    k_sem_give(_ICStream_objs[objID]->sema_producerEmptyFrames);
    // ret = xSemaphoreGive(_ICStream_objs[objID]->sema_producerEmptyFrames);

    // SemaphoreHandle_t sem = _ICStream_objs[objID]->sema_producerEmptyFrames;
    // xos_log_write(EmptyFramesIncrement_push_responser_Give,
    //          (uint32_t) sem,
    //          (uint32_t) uxSemaphoreGetCount(sem));

    // 非mutex, holder不同也通过.
    // __ASSERT_NO_MSG(pdPASS == ret);

    ++Producer_emptyFramesIncrement_push_responser_Count;

    ++Producer_dataFramesIncrement_async_responser_exit;
}

// 数据帧增加的async response handler, ap<-cp
// 运行于: rpc后台task
// rpc类型: async response.
static void
_Producer_dataFramesIncrement_async_responser(urpc_frame * frame)
{
    // 无实际操作

    (void) frame;

    ++Producer_dataFramesIncrement_async_responser_Count;

    // LOG_DBG("%s\n", __FUNCTION__);
}
