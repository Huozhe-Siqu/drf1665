#ifndef _APP_DRF1665_H_
#define _APP_DRF1665_H_
#include "stdint.h"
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

#ifdef __cplusplus
extern "C" {
#endif

// 是否使用操作系统，0：不使用，1：使用freertos，2：使用zephyr
#define APP_DRF1665_USE_OS              1

// 串口收发的最大数据长度
#define APP_DRF1665_UART_MAX_LENGTH     64

// log重定义
#define APP_DRF1665_LOG_I               LOG_I
#define APP_DRF1665_LOG_E               LOG_E
#define APP_DRF1665_LOG_W               LOG_W
#define APP_DRF1665_LOG_D               LOG_D

typedef struct {
    uint16_t remote_short_addr;  /* 远程模块短地址 */
    uint8_t node_type;           /* 节点类型 */
    uint16_t pan_id;             /* PAN ID */
    uint8_t channel;             /* 频道 */
    uint8_t transmit_mode;       /* 传输模式 */
    uint16_t custom_addr;        /* 自定义地址 */
    uint8_t baud_rate;           /* 波特率 */
    uint8_t data_bits;           /* 数据位 */
    uint8_t stop_bits;           /* 停止位 */
    uint8_t parity;              /* 校验位 */
    uint8_t lora_param;          /* LoRa参数 */
} APP_DRF1665_REMOTE_PARAM_T;

typedef struct {
    /* ----------------------- 串口相关 ----------------------- */
    uint8_t rx_one_data;
    uint8_t rx_data[APP_DRF1665_UART_MAX_LENGTH];    
    uint8_t rx_len;
    uint8_t tx_data[APP_DRF1665_UART_MAX_LENGTH];
    uint8_t tx_len;  

    /* ----------------------- 基础参数（X4 ~ X27） ----------------------- */
    uint8_t node_type;              /* X4: 节点类型（01-03） */
    uint16_t pan_id;                /* X5~X6: PAN ID（0001-FF00） */
    uint8_t channel;                /* X7: 频道（14-46，对应433M/470M等频段） */
    uint8_t transmit_mode;          /* X8: 传输模式（01-05） */
    uint16_t custom_addr;           /* X9~X10: 自定义地址（0001-FF00） */
    uint16_t reserved1;             /* X11~X12: 保留值（固定 44 54） */
    uint8_t baud_rate;              /* X13: 波特率（02-08） */
    uint8_t data_bits;              /* X14: 数据位（固定 01） */
    uint8_t stop_bits;              /* X15: 停止位（固定 01） */
    uint8_t parity;                 /* X16: 校验位（01-03） */
    uint16_t reserved2;             /* X17~X18: 保留值（固定 4B AA） */
    uint8_t antenna_sel;            /* X19: 天线选择（无意义，默认 01） */
    uint8_t mac_addr[8];            /* X20~X27: MAC 地址（共8字节） */

    /* ------------------- 从模块预设参数（X28 ~ X43） ------------------- */
    uint8_t slave_node_type;        /* X28: 从模块节点类型（固定 03） */
    uint16_t slave_pan_id;          /* X29~X30: 从模块 PAN ID（0001-FF00） */
    uint8_t slave_channel;          /* X31: 从模块频道（需与主模块一致） */
    uint8_t slave_transmit_mode;    /* X32: 从模块传输模式（01-05） */
    uint16_t slave_custom_addr;     /* X33~X34: 从模块自定义地址（0001-FF00） */
    uint16_t slave_reserved1;       /* X35~X36: 从模块保留值（固定 44 54） */
    uint8_t slave_baud_rate;        /* X37: 从模块波特率（02-08） */
    uint8_t slave_data_bits;        /* X38: 从模块数据位（固定 01） */
    uint8_t slave_stop_bits;        /* X39: 从模块停止位（固定 01） */
    uint8_t slave_parity;           /* X40: 从模块校验位（01-03） */
    uint16_t slave_reserved2;       /* X41~X42: 从模块保留值（固定 4B AA） */
    uint8_t slave_antenna_sel;      /* X43: 从模块天线选择（无意义，默认 01） */

    /* ----------------------- 当前模块参数（X44 ~ X50） ----------------------- */
    uint8_t reserved3;              /* X44: 保留值（固定 01） */
    uint8_t is_encrypted;           /* X45: 是否加密（01-02） */
    uint32_t password;              /* X46~X49: 密码（00000001 - FFFFFFFE，共4字节） */
    uint8_t lora_param;             /* X50: LoRa 集成参数（03-0A 或 1E，对应扩频因子/FSK模式） */

    uint8_t module_type;            /* 模块种类 */
    uint8_t firmware_version;       /* 固件版本号 */

    uint8_t cur_set_cmd;            /* 当前设置命令 */

    uint8_t tx_power;               /* 发送功率 */
    bool data_accel;                /* 数据加速 */
    uint16_t short_addr;            /* 当前模块短地址，为MAC地址为第6个字节和第8个字节的组合 */

    APP_DRF1665_REMOTE_PARAM_T remote_param;    /* 远程模块参数 */
} APP_DRF1665_RUN_PARAM_T; 

// drf1665线程事件
typedef enum
{
    APP_DRF1665_THREAD_EVENT_START          = (1 << 0),             // 开始事件
    APP_DRF1665_THREAD_EVENT_STOP           = (1 << 1),             // 停止事件
    APP_DRF1665_THREAD_EVENT_REMOTE         = (1 << 2),             // 远程事件
}APP_DRF1665_THREAD_EVENT_T;

// 队列接受数据结构体
typedef struct
{
    uint32_t event;
}APP_DRF1665_QUEUE_PACKET_T;

extern APP_DRF1665_RUN_PARAM_T app_drf1665_run_param;

bool app_drf1665_sem_get(TickType_t timeout);
void app_drf1665_sem_release(void);
void app_drf1665_delay(uint32_t ms);
void app_drf1665_init(void);

#ifdef __cplusplus
}
#endif
#endif