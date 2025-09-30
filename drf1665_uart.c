#include "drf1665_uart.h"
#include "app_drf1665.h"
#include "drf1665_freertos.h"

static UART_HandleTypeDef drf1665_uart_handle; 

/**
 * @brief DRF1665无线模块接收中断数据处理函数
 * @details 该函数用于处理DRF1665模块的UART接收中断，将接收到的数据存储到接收缓冲区中，
 *          并启动下一次接收操作，最后唤醒数据处理线程
 * @param 无
 * @return 无
 */
void drf1665_rx_it_data_handle(void)
{
    // 将当前接收到的单字节数据存储到接收数据缓冲区的指定位置
    app_drf1665_run_param.rx_data[app_drf1665_run_param.rx_len] = app_drf1665_run_param.rx_one_data;

    // 更新接收数据长度，如果超出缓冲区最大长度则重置计数器
    if (++app_drf1665_run_param.rx_len > (APP_DRF1665_UART_MAX_LENGTH - 1))
    {
        app_drf1665_run_param.rx_len = 0;
    }
    
    // 重新启动UART中断接收，准备接收下一个字节数据
    HAL_UART_Receive_IT(&drf1665_uart_handle, &app_drf1665_run_param.rx_one_data, 1);	

    // 从ISR中唤醒数据处理线程，通知有新数据到达
    drf1665_freertos_wake_data_thread_from_isr();
}

/**
 * @brief DRF1665串口初始化
 * 
 * 配置引脚为uart模式，默认配置38400波特率
 * 
 * @return uint8_t 
 */
uint8_t drf1665_uart_init(void)
{
    // 配置引脚为uart模式
    pinmux_uart1_init(DRF1665_UART_TX_PIN, DRF1665_UART_RX_PIN);
    // 将Rx上拉，避免漏电
    io_pull_write(DRF1665_UART_RX_PIN, IO_PULL_UP);

    // 配置uart参数
    drf1665_uart_handle.Init.BaudRate = UART_BAUDRATE_115200;
    drf1665_uart_handle.UARTX = UART1;
    drf1665_uart_handle.Init.MSBEN = 0;
    drf1665_uart_handle.Init.Parity = UART_NOPARITY;
    drf1665_uart_handle.Init.StopBits = UART_STOPBITS1;
    drf1665_uart_handle.Init.WordLength = UART_BYTESIZE8;
    HAL_UART_Init(&drf1665_uart_handle);

    // 配置中断
    HAL_UART_Receive_IT(&drf1665_uart_handle, &app_drf1665_run_param.rx_one_data, 1);

    return 0;
}

/**
 * @brief DRF1665串口反初始化
 * 
 * 首先反初始化外设
 * 再反初始化IO
 * 
 * @return void
 */
void drf1665_uart_deinit(void)
{
    // 首先反初始化外设
    HAL_UART_DeInit(&drf1665_uart_handle);

    // 再反初始化IO
    pinmux_uart1_deinit();
}


/**
 * @brief  esp8285发送AT指令
 * 
 * 如果发送指令超时，会重复在发送两次，如果还没有响应，则表示失败
 * 
 * @param  cmd: 指令字符串
 * @param  len: 指令长度
 * @param  timeout: 超时时间
 */
bool drf1665_send_at_cmd(uint8_t *cmd,uint16_t len,size_t timeout)
{
    uint8_t retry_count = 0;
    bool success = false;

    // 最大循环三次
    while (retry_count < DRF1665_UART_REPEAT_CMD_NUM)
    {
        // 发送指令
        HAL_UART_Transmit_IT(&drf1665_uart_handle,cmd,len);
        // 等待返回ok
        if(app_drf1665_sem_get(timeout ) == true)
        {
            // 成功接收到响应
            success = true;
            break;
        }
        else
        {
            // 超时，没有响应
            retry_count++;
            APP_DRF1665_LOG_E("send timeout,retry");
        }
    }
    
    return success;
}

/**
 * @brief 通过UART接口发送DRF1665数据
 * @param data 指向要发送数据的指针
 * @param len 要发送数据的长度
 * @return 无返回值
 * 
 * 该函数使用中断方式通过UART接口发送指定长度的数据
 */
void drf1665_send_data(uint8_t *data,uint16_t len)
{
    // 发送数据
    HAL_UART_Transmit_IT(&drf1665_uart_handle,data,len);
}
