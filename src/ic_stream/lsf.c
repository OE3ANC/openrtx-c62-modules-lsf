// 本模块配置
#include "lsf_config.h"

// 本单元
#include "lsf.h"

// 本模块
#include "ic_common.h"
#include "ic_property.h"

// 其他模块
#include "ic_proxy.h"
#include "rpc_client.h"

// log模块
#include "venus_log.h"

// 平台
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

// 标准库
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

// \------------------------------------------------------------
// 对象实例定义

// 不存在对象的核间共享部分

// 对象的单核私有部分
// struct lsf {
//     //
//     int dummy;
// };

// static lsf s_lsf_module;

// \------------------------------------------------------------

// \------------------------------------------------------------
// 类静态数据和类静态方法
// TODO: 与远程通信相关的操作似乎可以抽出在通信基类?

// 模块初始化计数
static bool _lsf_module_isInited = false;

// \------------------------------------------------------------

// \------------------------------------------------------------
// 实现
// TODO: 所有函数加assert

/**
  \brief       lsf模块初始化
  \returns
   - \b  0: function succeeded
   - \b -1: function failed
*/
int lsf_init(void)
{
    CLOGD("[api] %s", __FUNCTION__);

    // 已经初始化过, 则忽略后续
    if (_lsf_module_isInited) {
//        *out_handle = & s_lsf_module;
        return 0;
    }
    _lsf_module_isInited = true;

    // rpc初始化, 以便挂接handler, 不启动
    RPC_Client_init();

    // 其中挂接handler
    LsfPropertyService_init();

    return LSF_SUCCESS;
}

/**
  \brief       连接ap/cp
  \returns
   - \b  0: function succeeded
   - \b -1: function failed
*/
int lsf_connect(void)
{
    CLOGD("[api] %s", __FUNCTION__);

    // 初始化Proxy, 初始化内置rpc机制, 注册到rpc
    IC_Proxy_init();

    // rpc启动, 并与server同步
    RPC_Client_Start();

    return LSF_SUCCESS;
}

/*
    各service处发布一张局部清单. 模块性更好.
    对ap来说, 各service-client(AP)只关心其使用到的 service核间属性 清单.
*/
int lsf_import_properties(int group_id, LsfPropertyConfig *config_array, int config_count)
{
    CLOGD("[api] %s", __FUNCTION__);

    // 错误值转义后返回

    return LsfPropertyService_addGroup(group_id, config_array, config_count);
}

/**
  \brief       设置 核间属性, 同步阻塞
  \returns
   - \b  0: function succeeded
   - \b -1: function failed
*/
int lsf_set(int group_id, int property_id, LsfVariant *var)
{
    // TODO: 合法性检查
    int ret;

    CLOGD("[api] %s", __FUNCTION__);

    // 查询不到条目则返回出错,

    LsfProperty *property;

    // 获取 proxy对象
    do {
        // 没找到, 返回出错? 继续查询吧
        ret = LsfPropertyService_getProperty(group_id, property_id, &property);

        if (IC_OK != ret) {
            // 重试间隔, 放到config中?
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    } while (IC_OK != ret);

    // 使用前, (先进行 对象级 连接? 没必要?) 再远程方法调用

    // 找到: set它
    LsfProperty_set(property, group_id, property_id, var);

    return LSF_SUCCESS;
}

/**
  \brief       读取 核间属性, 同步阻塞
  \returns
   - \b  0: function succeeded
   - \b -1: function failed
*/
int lsf_get(int group_id, int property_id, LsfVariant **out_var)
{
    // TODO: 合法性检查
    int ret;

    CLOGD("[api] %s", __FUNCTION__);

    // 查询不到条目则返回出错,

    LsfProperty *property;

    // 获取 proxy对象
    do {
        // 没找到, 返回出错? 继续查询吧
        ret = LsfPropertyService_getProperty(group_id, property_id, &property);

        if (IC_OK != ret) {
            // 重试间隔, 放到config中?
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    } while (IC_OK != ret);

    // 使用前, (先进行 对象级 连接? 没必要?) 再远程方法调用

    LsfProperty_get(property, group_id, property_id, out_var);

    return LSF_SUCCESS;
}

/**
  \brief       断开连接ap/cp
  \returns
   - \b  0: function succeeded
   - \b -1: function failed
*/
int lsf_disconnect(void)
{
    return LSF_SUCCESS;
}

/**
  \brief       lsf模块去初始化
  \returns
   - \b  0: function succeeded
   - \b -1: function failed
*/
int lsf_uninit(void)
{
    return LSF_SUCCESS;
}
