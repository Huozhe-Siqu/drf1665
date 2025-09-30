/*
 * @Author: 苏俊
 * @Date: 2025-09-25 12:10:15
 * @LastEditors: 苏俊
 * @LastEditTime: 2025-09-27 15:29:57
 * @FilePath: \pet\examples\ble\ble_uart_server\application\app_lora\drf1665_freertos.c
 * @Description: 
 * 
 * Copyright (c) 2025 by ${苏俊}, All Rights Reserved. 
 */
#include "drf1665_freertos.h"

// 创建信号量
static SemaphoreHandle_t drf1665_sem = NULL;

// 线程的句柄
static TaskHandle_t drf1665_freertos_thread;

// 创建队列，用于传输事件和数据
static QueueHandle_t drf1665_freertos_queue;

// 数据处理线程的句柄
static TaskHandle_t drf1665_freertos_data_handle_thread;

/**
 * @brief 初始化DRF1665模块的FreeRTOS二进制信号量
 * 
 * 该函数创建一个二进制信号量用于DRF1665模块的任务同步，
 * 信号量句柄存储在全局变量drf1665_sem中
 * 
 * @param 无参数
 * @return 无返回值
 */
void drf1665_freertos_sem_init(void)
{
    /* 创建二进制信号量用于任务间同步 */
    drf1665_sem = xSemaphoreCreateBinary();
}

/**
 * @brief 获取DRF1665设备的FreeRTOS信号量（带超时机制）
 * 
 * 该函数尝试获取DRF1665设备的互斥信号量，用于保护对设备的并发访问。
 * 如果信号量不可用，函数将阻塞等待直到超时。
 * 
 * @param timeout 等待信号量的超时时间（毫秒）
 * 
 * @return true  成功获取信号量
 * @return false 等待超时，未能获取信号量
 */
bool drf1665_freertos_sem_get_timeout(TickType_t timeout)
{
    /* 调用FreeRTOS信号量获取函数，将毫秒超时时间转换为系统节拍数 */
    return xSemaphoreTake(drf1665_sem,pdMS_TO_TICKS(timeout));
}

/**
 * @brief 释放DRF1665设备的FreeRTOS信号量
 * 
 * 该函数用于释放名为drf1665_sem的FreeRTOS信号量，通常在DRF1665设备操作完成后调用，
 * 以通知其他等待该信号量的任务可以继续执行。
 * 
 * @param 无
 * 
 * @return 无
 * 
 * @note 该函数内部调用FreeRTOS的xSemaphoreGive() API来释放信号量
 */
void drf1665_freertos_sem_give(void)
{
    xSemaphoreGive(drf1665_sem);
}

/**
 * @brief 向DRF1665 FreeRTOS队列发送事件
 * 
 * 该函数将指定的事件打包成队列数据包，并发送到DRF1665的FreeRTOS队列中，
 * 用于线程间通信，通常用于向BLE命令线程发送事件。
 * 
 * @param evnet 要发送的事件类型
 * @return uint8_t 返回0表示发送成功
 */
uint8_t drf1665_freertos_send_event(APP_DRF1665_THREAD_EVENT_T evnet)
{
    // 替换为队列
    APP_DRF1665_QUEUE_PACKET_T packet;

    packet.event = evnet; // 设置要发送的事件
    if (xQueueSend(drf1665_freertos_queue, &packet, portMAX_DELAY) == errQUEUE_FULL) 
    {
        APP_DRF1665_LOG_E("errQUEUE_FULL"); // 如果队列已满，则记录错误日志
    }

    // 成功发送事件后，返回0
    return 0;
}

/**
 * @brief 从DRF1665的FreeRTOS队列中获取数据包
 * 
 * 该函数从DRF1665模块的FreeRTOS消息队列中接收数据包，使用最大阻塞时间等待队列中有数据可用。
 * 
 * @param packet 指向APP_DRF1665_QUEUE_PACKET_T结构体的指针，用于存储从队列中接收到的数据包
 * 
 * @return BaseType_t 队列接收操作的结果，pdTRUE表示成功接收到数据，pdFALSE表示接收失败
 */
BaseType_t drf1665_freertos_get_queue(APP_DRF1665_QUEUE_PACKET_T *packet)
{
    return xQueueReceive(drf1665_freertos_queue, packet, portMAX_DELAY);
}

/**
 * @brief 从ISR中唤醒DRF1665 FreeRTOS数据处理线程
 * 
 * 该函数用于在中断服务例程中通知数据处理线程有新的数据需要处理，
 * 通过任务通知机制实现线程唤醒，避免使用传统信号量带来的开销。
 * 
 * @note 该函数只能在中断服务例程中调用，不能在任务上下文中使用
 * @note 需要确保drf1665_freertos_data_handle_thread句柄已正确初始化
 */
void drf1665_freertos_wake_data_thread_from_isr(void)
{
    // 唤醒线程
    BaseType_t higherPriorityTaskWoken = pdFALSE;
    vTaskNotifyGiveFromISR(drf1665_freertos_data_handle_thread, &higherPriorityTaskWoken);
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
}

/**
 * @brief drf1665线程创建
*/
void drf1665_freertos_thread_create(TaskFunction_t thread_handler,TaskFunction_t data_thread_handler)
{   
    // 创建信号量
    drf1665_freertos_sem_init();

    // 创建队列，如果发生指令溢出，可以增大队列长度
    drf1665_freertos_queue = xQueueCreate(5,sizeof(APP_DRF1665_QUEUE_PACKET_T));
    if(drf1665_freertos_queue == NULL)
    {
        APP_DRF1665_LOG_E("drf1665 queue ERROR_NO_MEM");
    }

    // 创建任务
    if(pdPASS != xTaskCreate(thread_handler,                            // drf1665 线程处理函数
                            "drf1665",                                  // 任务名称
                            DRF1665_FREERTOS_THREAD_STACK_SIZE,         // 任务栈大小
                            NULL,                                       // 参数，无
                            DRF1665_FREERTOS_THREAD_PRIORITY,           // 任务优先级
                            &drf1665_freertos_thread))                  // 任务句柄
    {
        APP_DRF1665_LOG_E("drf1665 thread ERROR_NO_MEM");
    }

    // 创建数据任务
    if(pdPASS != xTaskCreate(data_thread_handler,                       // drf1665 数据线程处理函数
                            "drf1665 data",                             // 任务名称
                            DRF1665_FREERTOS_DATA_THREAD_STACK_SIZE,    // 任务栈大小
                            NULL,                                       // 参数，无
                            DRF1665_FREERTOS_DATA_HANDLE_THREAD_PRIORITY,    // 任务优先级
                            &drf1665_freertos_data_handle_thread))      // 任务句柄
    {
        APP_DRF1665_LOG_E("drf1665 data thread ERROR_NO_MEM");
    }
}
