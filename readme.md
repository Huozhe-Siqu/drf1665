<!--
 * @Author: 苏俊
 * @Date: 2025-09-30 15:33:15
 * @LastEditors: 苏俊
 * @LastEditTime: 2025-09-30 16:15:36
 * @FilePath: \pet\examples\ble\ble_uart_server\application\app_lora\readme.md
 * @Description: 
 * 
 * Copyright (c) 2025 by ${苏俊}, All Rights Reserved. 
-->
# DRF1665模块驱动
本程序是基于中鼎泰克电子的LORA DRF1665模块编写的驱动的程序，适配freertos操作系统，兼容凌思微的LE5010蓝牙芯片，实现了模块所有指令的以及响应解析
- drf1665_drv: 发送指令和指令解析，以及电源引脚控制
	- DRF1665_DRV_PRINT_PARAM_ENABLED：可以控制打不打印解析的参数，调试可开
- drf1665_freeros: 关于freertos的函数，信号量，队列，线程（事件处理线程 + 数据处理线程）
- drf1665_uart: 关于串口的配置，数据发送接口
- app_drf1665: 对于drf1665的具体操作
	- APP_DRF1665_LOG: 根据自己的SDK改