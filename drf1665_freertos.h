#ifndef _DRF1665_FREERTOS_H_
#define _DRF1665_FREERTOS_H_
#include <string.h>
#include <stdlib.h>
#include "platform.h"
#include "ls_hal_timer.h"
#include <math.h>
#include <stdio.h>
#include "log.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "event_groups.h"
#include "semphr.h"

#include "app_drf1665.h"

#ifdef __cplusplus
extern "C" {
#endif
// 线程堆栈大小
#define DRF1665_FREERTOS_THREAD_STACK_SIZE        	    (160)
#define DRF1665_FREERTOS_DATA_THREAD_STACK_SIZE    	    (240)

// 线程优先级
#define DRF1665_FREERTOS_THREAD_PRIORITY          	    (3)

// 数据处理线程线程优先级
#define DRF1665_FREERTOS_DATA_HANDLE_THREAD_PRIORITY	(4)

void drf1665_freertos_sem_init(void);
bool drf1665_freertos_sem_get_timeout(TickType_t timeout);
void drf1665_freertos_sem_give(void);
uint8_t drf1665_freertos_send_event(APP_DRF1665_THREAD_EVENT_T evnet);
BaseType_t drf1665_freertos_get_queue(APP_DRF1665_QUEUE_PACKET_T *packet);
void drf1665_freertos_wake_data_thread_from_isr(void);
void drf1665_freertos_thread_create(TaskFunction_t thread_handler,TaskFunction_t data_thread_handler);
#ifdef __cplusplus
}
#endif

#endif