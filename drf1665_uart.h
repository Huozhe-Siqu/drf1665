/*
 * @Author: 苏俊
 * @Date: 2025-09-23 11:58:45
 * @LastEditors: 苏俊
 * @LastEditTime: 2025-09-26 16:04:30
 * @FilePath: \pet\examples\ble\ble_uart_server\application\app_lora\drf1665_uart.h
 * @Description: 
 * 
 * Copyright (c) 2025 by ${苏俊}, All Rights Reserved. 
 */
#ifndef _DRF1665_UART_H_
#define _DRF1665_UART_H_
#include "stdio.h"
#include "stdint.h"
#include "ls_hal_uart.h"
#include "ls_soc_gpio.h"
#include "log.h"
#include "platform.h"
#include "ls_sys.h"
#include "string.h"

#ifdef __cplusplus
extern "C" {
#endif

// 串口收发引脚
#define DRF1665_UART_TX_PIN             	PA14
#define DRF1665_UART_RX_PIN             	PA15

// 重复发送指令次数
#define DRF1665_UART_REPEAT_CMD_NUM         3

void drf1665_rx_it_data_handle(void);
uint8_t drf1665_uart_init(void);
void drf1665_uart_deinit(void);
bool drf1665_send_at_cmd(uint8_t *cmd,uint16_t len,size_t timeout);
void drf1665_send_data(uint8_t *data,uint16_t len);
#ifdef __cplusplus
}
#endif

#endif