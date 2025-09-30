#include "app_drf1665.h"

#include "drf1665_freertos.h"
#include "drf1665_drv.h"
#include "drf1665_uart.h"

// 初始化运行参数结构体
APP_DRF1665_RUN_PARAM_T app_drf1665_run_param = 
{
    .tx_power = 0x0A,
    .data_accel = false,
};

// 获取信号量，需要返回
bool app_drf1665_sem_get(TickType_t timeout)
{
#if APP_DRF1665_USE_OS == 1
    return drf1665_freertos_sem_get_timeout(timeout);
#endif
}

// 释放信号量
void app_drf1665_sem_release(void)
{
#if APP_DRF1665_USE_OS == 1
    drf1665_freertos_sem_give();
#endif
}

// 延迟，单位ms
void app_drf1665_delay(uint32_t ms)
{
#if APP_DRF1665_USE_OS == 1
    vTaskDelay(pdMS_TO_TICKS(ms));
#else

#endif
}

void app_drf1665_send_event(APP_DRF1665_THREAD_EVENT_T event)
{
#if APP_DRF1665_USE_OS == 1
    drf1665_freertos_send_event(event);
#endif
}

#if APP_DRF1665_USE_OS == 1
/**
 * @brief drf1665线程处理函数
*/
static void app_drf1665_thread_handler(void * arg)
{
    BaseType_t xResult;
    APP_DRF1665_QUEUE_PACKET_T packet = {0};

    while (1)
    {
        // 等待事件，释放线程，不占用cpu
        xResult = drf1665_freertos_get_queue(&packet);

        // 判断rxbits，分析是哪个事件触发任务
        if(xResult == pdPASS)
        {
            switch (packet.event)
            {
                // 处理开始任务
                case APP_DRF1665_THREAD_EVENT_START:
                    // 初始化电源引脚
                    drf1665_drv_gpio_init();
                    // 打开电源
                    DRF1665_DRV_POWER_ON();
                    // 延迟200ms
                    app_drf1665_delay(200);

                    // 初始化串口
                    drf1665_uart_init();

                    // 发送连接模块指令
                    drf1665_drv_cmd_conn_module();
#if 1
                    // 发送重启指令
                    drf1665_drv_cmd_module_reset();

                    // 延迟
                    app_drf1665_delay(2000);

                    // 发送读取参数指令
                    drf1665_drv_cmd_read_module_param();
                    // 写入参数
                    // drf1665_drv_cmd_write_param();

                    // 设置发射功率
                    // drf1665_drv_cmd_set_tx_power(app_drf1665_run_param.tx_power);
                    // 设置数据加速功能
                    // drf1665_drv_cmd_set_data_accel(app_drf1665_run_param.data_accel);
                    // 发送重启指令,重启生效
                    // drf1665_drv_cmd_module_reset();

                    // 进入配网
                    drf1665_drv_cmd_enter_networking();
                    // 最长等待时间30s
                    app_drf1665_delay(30000);
                    // 打印配网超时，自动退出
                    APP_DRF1665_LOG_I("Network timeout, automatically exiting.");

                    // 模块收到任何指令后，会暂停无线数据收发20s
                    app_drf1665_delay(20000);

                    // 发送测试数据
                    drf1665_drv_cmd_send_test_data();
#endif
                    // 进入低功耗
                    drf1665_drv_cmd_enter_low_power();

                    // 唤醒
                    // drf1665_drv_wakeup();

                    // 发送连接模块指令，看是否唤醒成功
                    // drf1665_drv_cmd_conn_module();

                    // 发送停止事件
                    app_drf1665_send_event(APP_DRF1665_THREAD_EVENT_STOP);

                    break;

                case APP_DRF1665_THREAD_EVENT_STOP:
                    // 关闭电源
                    DRF1665_DRV_POWER_OFF();

                    // 反初始化uart
                    drf1665_uart_deinit();
                    break;

                case APP_DRF1665_THREAD_EVENT_REMOTE:
                    // 模块收到任何指令后，会暂停无线数据收发20s
                    app_drf1665_delay(20000);
                    // 读取远程模块参数
                    app_drf1665_run_param.remote_param.remote_short_addr = 0x6019;
                    drf1665_drv_cmd_remote_read_param(app_drf1665_run_param.remote_param.remote_short_addr);

                    // 写入远程模块参数
                    drf1665_drv_cmd_remote_write_param(&app_drf1665_run_param.remote_param);

                    // 重启远程模块
                    drf1665_drv_cmd_remote_reset(app_drf1665_run_param.remote_param.remote_short_addr);
                    break;

                default:
                    APP_DRF1665_LOG_E("APP_DRF1665_THREAD_EVENT_UNKNOWN = %x",packet.event);
                    break;
            }
        }
    }
}

/**
 * @brief 统一处理指令回复结果的辅助函数
 * @param ret 解析函数返回值（0=成功，其他=失败/状态码）
 * @param parse_ok_msg 成功时的日志描述
 */
static void handle_cmd_result(int8_t ret, const char *parse_ok_msg)
{
    if (ret == 0) 
    {
        LOG_HEX(app_drf1665_run_param.rx_data, app_drf1665_run_param.rx_len);
        APP_DRF1665_LOG_I("%s ok", parse_ok_msg);
        app_drf1665_sem_release();
        app_drf1665_run_param.rx_len = 0;
    } 
    else if ((ret == DRF1665_CMD_STATUS_FAILED) || (ret == DRF1665_CMD_STATUS_FORBIDDEN)) 
    {
        APP_DRF1665_LOG_E("cmd set fail or forbid");
    }
}

static void app_drf1665_rx_data_handle(void)
{
    int8_t ret = 0;

    switch (app_drf1665_run_param.cur_set_cmd)
    {
        case DRF1665_DRV_CMD_CONNECT_MODULE:
            ret = drf1665_parse_connect_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param
            );
            handle_cmd_result(ret, "parse_connect_reply");
            break;

        case DRF1665_DRV_CMD_READ_MODULE_PARAM:
            ret = drf1665_parse_read_param_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param
            );
            handle_cmd_result(ret, "parse_read_param_reply");
            break;

        case DRF1665_DRV_CMD_MODULE_RESET:
            ret = drf1665_parse_module_reset_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len
            );
            handle_cmd_result(ret, "parse_module_reset_reply");
            break;

        case DRF1665_DRV_CMD_ENTER_LOW_POWER:
            ret = drf1665_parse_enter_low_power_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len
            );
            handle_cmd_result(ret, "parse_enter_low_power_reply");
            break;

        case DRF1665_DRV_CMD_ENTER_NETWORKING:
            ret = drf1665_parse_enter_networking_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len
            );
            handle_cmd_result(ret, "parse_enter_networking_reply");
            break;

        case DRF1665_DRV_CMD_SET_TX_POWER:
            ret = drf1665_parse_set_tx_power_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param.tx_power
            );
            handle_cmd_result(ret, "parse_set_tx_power_reply");
            break;
        
        case DRF1665_DRV_CMD_TOGGLE_DATA_ACCEL:
            ret = drf1665_parse_set_data_accel_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param.data_accel
            );
            handle_cmd_result(ret, "parse_set_data_accel_reply");
            break;

        case DRF1665_DRV_CMD_WRITE_MODULE_PARAM:
            ret = drf1665_parse_write_param_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len
            );
            handle_cmd_result(ret, "parse_write_param_reply");
            break;

        case DRF1665_DRV_CMD_REMOTE_READ_PARAM:
            ret = drf1665_parse_remote_read_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param.remote_param);
            handle_cmd_result(ret, "parse_remote_read_reply");
            break;

        case DRF1665_DRV_CMD_REMOTE_WRITE_PARAM:
            ret = drf1665_parse_remote_write_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param.remote_param.remote_short_addr);
            handle_cmd_result(ret, "parse_remote_write_reply");
            break;

        case DRF1665_DRV_CMD_REMOTE_RESET_MODULE:
            ret = drf1665_parse_remote_reset_reply(
                app_drf1665_run_param.rx_data,
                app_drf1665_run_param.rx_len,
                &app_drf1665_run_param.remote_param.remote_short_addr);
            handle_cmd_result(ret, "parse_remote_reset_reply");
            break;
        
        default:
            // 数组越界检查：确保rx_len足够访问前3个字节
            if (app_drf1665_run_param.rx_len >= 6 &&
                app_drf1665_run_param.rx_data[0] == 0x01 && 
                app_drf1665_run_param.rx_data[1] == 0x02 && 
                app_drf1665_run_param.rx_data[2] == 0x03)
            {
                APP_DRF1665_LOG_I("接收从End Device发送来的测试数据:");
                LOG_HEX(app_drf1665_run_param.rx_data, app_drf1665_run_param.rx_len);

                // 清空数据
                app_drf1665_run_param.rx_len = 0;

                // 发送远程模块测试
                app_drf1665_send_event(APP_DRF1665_THREAD_EVENT_REMOTE);
            }
            break;
    }
}

/** 
 * @brief app drf1665数据处理线程创建
*/
static void app_drf1665_data_thread_handler(void * arg)
{
    while (1)
    {
        // 首先等待触发
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);

        // 数据处理
        app_drf1665_rx_data_handle();
    }
}
#endif

void app_drf1665_init(void)
{
    // 创建线程，队列，信号量
    drf1665_freertos_thread_create(app_drf1665_thread_handler,app_drf1665_data_thread_handler);

    // 发送开始事件
    app_drf1665_send_event(APP_DRF1665_THREAD_EVENT_START);
}
