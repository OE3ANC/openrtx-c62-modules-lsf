/*
 * venus_log.h
 *
 *  Created on: 2020年8月17日
 *      Author: USER
 */

#ifndef INCLUDE_DEBUG_VENUS_LOG_H_
#define INCLUDE_DEBUG_VENUS_LOG_H_

#define CLOG_LEVEL_NONE         0
#define CLOG_LEVEL_ERR          1
#define CLOG_LEVEL_WRN          2
#define CLOG_LEVEL_INF          3
#define CLOG_LEVEL_DBG          4
#define CLOG_LEVEL_VBS          5

#ifndef CLOG_LEVEL
#define CLOG_LEVEL              CLOG_LEVEL_DBG
#endif

#define CLOG(fmt, ...)          //printf(fmt, ##__VA_ARGS__)
#define CLOG_(lvl, fmt, ...)    do { if (CLOG_LEVEL >= lvl) CLOG(fmt, xTaskGetTickCount() * 10, ##__VA_ARGS__); } while(0)
#define CLOGE(fmt, ...)         CLOG_(CLOG_LEVEL_ERR, "[A/E:%d]\e[0;31m" fmt "\e[0m\n", ##__VA_ARGS__)
#define CLOGW(fmt, ...)         CLOG_(CLOG_LEVEL_WRN, "[A/W:%d]\e[0;35m" fmt "\e[0m\n", ##__VA_ARGS__)
#define CLOGI(fmt, ...)         CLOG_(CLOG_LEVEL_INF, "[A/I:%d]\e[0;33m" fmt "\e[0m\n", ##__VA_ARGS__)
#define CLOGD(fmt, ...)         CLOG_(CLOG_LEVEL_DBG, "[A/D:%d]\e[0;34m" fmt "\e[0m\n", ##__VA_ARGS__)
#define CLOGV(fmt, ...)         CLOG_(CLOG_LEVEL_VBS, "[A/V:%d]\e[0;36m" fmt "\e[0m\n", ##__VA_ARGS__)

#define VENUS_LOG 0

#if VENUS_LOG
#define LOGD(fmt, ...) printk(fmt "\n", ##__VA_ARGS__)
#define LOGI(fmt, ...) printk(fmt "\n", ##__VA_ARGS__)
#define LOGW(fmt, ...) printk(fmt "\n", ##__VA_ARGS__)
#define LOGE(fmt, ...) printk(fmt "\n", ##__VA_ARGS__)
#else
#define LOGD(...) while(0){}
#define LOGI(...) while(0){}
#define LOGW(...) while(0){}
#define LOGE(...) while(0){}
#endif

#endif /* INCLUDE_DEBUG_VENUS_LOG_H_ */
