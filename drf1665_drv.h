#ifndef _drf1665_drv_h_
#define _drf1665_drv_h_ 
#include <stdint.h>
#include "log.h"
#include "app_drf1665.h"
#include "ls_soc_gpio.h"
#ifdef __cplusplus
extern "C" {
#endif

// 是否启用参数打印
#define DRF1665_DRV_PRINT_PARAM_ENABLED     1

// 发送包头
#define DRF1665_DRV_TX_HEADER               0xFC
// 接收包头
#define DRF1665_DRV_RX_HEADER               0xFA
// 指令固定数据
#define DRF1665_DRV_CMD_FIX_DATA            ((uint8_t[]){0x44, 0x54, 0x4B})
// 固定数据长度（3字节）
#define DRF1665_FIX_DATA_LEN                3   

// 电源控制引脚
#define DRF1665_DRV_POWER_PIN               PB03
#define DRF1665_DRV_POWER_ON()              io_set_pin(DRF1665_DRV_POWER_PIN)
#define DRF1665_DRV_POWER_OFF()             io_clr_pin(DRF1665_DRV_POWER_PIN)

// 按键控制引脚
// NOTE: 不使用时，配置为输入（无上下拉状态），或悬空
// 建议接按键使用
// 如果模块进入了低功耗模式，则需要拉低Key引脚3ms，然后拉高电平，控制完成后，设置为输入模式
#define DRF1665_DRV_KEY_PIN                 PA13
#define DRF1665_DRV_KEY_ON()                io_set_pin(DRF1665_DRV_KEY_PIN)
#define DRF1665_DRV_KEY_OFF()               io_clr_pin(DRF1665_DRV_KEY_PIN)

// 复位控制引脚
// NOTE: 不使用时，配置为输入（无上下拉状态），或悬空，待模块稳定运行2s后才可控制RESET
// 建议接按键使用
#define DRF1665_DRV_RESET_PIN               PA12
#define DRF1665_DRV_RESET_ON()              io_set_pin(DRF1665_DRV_RESET_PIN)
#define DRF1665_DRV_RESET_OFF()             io_clr_pin(DRF1665_DRV_RESET_PIN)


typedef enum {
    DRF1665_DRV_CMD_CONNECT_MODULE          = 0x01,     // 连接模块
    DRF1665_DRV_CMD_READ_MODULE_PARAM       = 0x02,     // 读取模块参数
    DRF1665_DRV_CMD_WRITE_MODULE_PARAM      = 0x03,     // 写模块参数
    DRF1665_DRV_CMD_MODULE_RESET            = 0x04,     // 模块重启
    DRF1665_DRV_CMD_RESERVED                = 0x05,     // 保留（无功能）
    DRF1665_DRV_CMD_REMOTE_READ_PARAM       = 0x06,     // 远程读某个模块参数（只对 Coordinator 有效）
    DRF1665_DRV_CMD_REMOTE_RESET_MODULE     = 0x07,     // 远程重启某个模块（只对 Coordinator 有效）
    DRF1665_DRV_CMD_REMOTE_WRITE_PARAM      = 0x08,     // 远程写某个模块参数（只对 Coordinator 有效）
    DRF1665_DRV_CMD_ENTER_LOW_POWER         = 0x09,     // 设定模块进入低功耗（对所有节点类型有效）
    DRF1665_DRV_CMD_ENTER_NETWORKING        = 0x0C,     // 设定模块进入配网状态（对所有节点类型有效）
    DRF1665_DRV_CMD_SET_TX_POWER            = 0x31,     // 设定模块的发射信号强度（对所有节点类型有效）
    DRF1665_DRV_CMD_TOGGLE_DATA_ACCEL       = 0x10,     // 打开/关闭数据传输加速（只对 Coordinator 设置，全网有效）
} DRF1665_DRV_CMD_T;

typedef enum {
    DRF1665_CMD_STATUS_SUCCESS              = 0x0A,     /* 指令成功 */
    DRF1665_CMD_STATUS_FAILED               = 0x0B,     /* 指令失败 */
    DRF1665_CMD_STATUS_FORBIDDEN            = 0x0C      /* 禁止设置 */
} DRF1665_CMD_STATUS_T;

// 节点类型
typedef enum {
    DRF1665_NODE_TYPE_COORDINATOR           = 0x01,     // 协调器
    DRF1665_NODE_TYPE_ROUTER                = 0x02,     // 路由器
    DRF1665_NODE_TYPE_END_DEVICE            = 0x03      // 终端设备
} DRF1665_NODE_TYPE_T;

// 传输模式
typedef enum {
    DRF1665_TRANSMIT_MODE_TRANSPARENT       = 0x01,     /* 透明传输 */
    DRF1665_TRANSMIT_MODE_CUSTOM_ADDR,                  /* 透传+自定义地址 */
    DRF1665_TRANSMIT_MODE_SHORT_ADDR,                   /* 透传+短地址 */
    DRF1665_TRANSMIT_MODE_MAC_ADDR,                     /* 透传+MAC地址 */
    DRF1665_TRANSMIT_MODE_N_TO_N                        /* N-N透传 */
} DRF1665_TRANSMIT_MODE_T;

typedef enum {
    DRF1665_BAUDRATE_2400                   = 0x02,     /* 2400 波特率 */
    DRF1665_BAUDRATE_4800,                              /* 4800 波特率 */
    DRF1665_BAUDRATE_9600,                              /* 9600 波特率 */
    DRF1665_BAUDRATE_19200,                             /* 19200 波特率 */
    DRF1665_BAUDRATE_38400,                             /* 38400 波特率 */
    DRF1665_BAUDRATE_57600,                             /* 57600 波特率 */
    DRF1665_BAUDRATE_115200                             /* 115200 波特率 */
} DRF_BAUDRATE_T;

typedef enum {
    DRF1665_LORA_PARAM_SF12                 = 0x03,     /* SF=12，扩频因子=4096 */
    DRF1665_LORA_PARAM_SF11                 = 0x04,     /* SF=11，扩频因子=2048 */
    DRF1665_LORA_PARAM_SF10                 = 0x05,     /* SF=10，扩频因子=1024 */
    DRF1665_LORA_PARAM_SF9                  = 0x06,     /* SF=9，扩频因子=512 */
    DRF1665_LORA_PARAM_SF8                  = 0x07,     /* SF=8，扩频因子=256 */
    DRF1665_LORA_PARAM_SF7                  = 0x08,     /* SF=7，扩频因子=128 */
    DRF1665_LORA_PARAM_SF6                  = 0x09,     /* SF=6，扩频因子=64 */
    DRF1665_LORA_PARAM_SF5                  = 0x0A,     /* SF=5，扩频因子=32 */
    DRF1665_LORA_PARAM_FSK                  = 0x1E      /* FSK-30，DataRate=250Kbps */
} DRF1665_LORA_INTEGRATION_PARAM_T;

// 加密方式
typedef enum {
    DRF1665_ENCRYPT_NONE                    = 0x00,     /* 无加密 */
    DRF1665_ENCRYPT_ENABLED                 = 0x01      /* 加密 */
} DRF1665_ENCRYPT_TYPE_T;

// 读取模块参数指令和响应解析
int drf1665_parse_read_param_reply(uint8_t *rx_buf, uint16_t buf_len, APP_DRF1665_RUN_PARAM_T *param);
void drf1665_drv_cmd_read_module_param(void);

// 连接模块指令和响应解析
int drf1665_parse_connect_reply(uint8_t *rx_buf, uint16_t buf_len, APP_DRF1665_RUN_PARAM_T *param);
void drf1665_drv_cmd_conn_module(void);

// 重启模块指令和响应解析
int drf1665_parse_module_reset_reply(uint8_t *rx_buf, uint16_t buf_len);
void drf1665_drv_cmd_module_reset(void);

// 进入低功耗指令和响应解析
int drf1665_parse_enter_low_power_reply(uint8_t *rx_buf, uint16_t buf_len);
void drf1665_drv_cmd_enter_low_power(void);

// 进入配网状态指令和响应解析
int drf1665_parse_enter_networking_reply(uint8_t *rx_buf, uint16_t buf_len);
void drf1665_drv_cmd_enter_networking(void);

// 设置发射信号强度指令和响应解析
int drf1665_parse_set_tx_power_reply(uint8_t *rx_buf, uint16_t buf_len, uint8_t *actual_tx_power);
void drf1665_drv_cmd_set_tx_power(uint8_t tx_power);

// 设置数据传输加速指令和响应解析
int drf1665_parse_set_data_accel_reply(uint8_t *rx_buf, uint16_t buf_len, bool *actual_enable);
void drf1665_drv_cmd_set_data_accel(bool enable);

// 写模块参数指令和响应解析
int drf1665_parse_write_param_reply(uint8_t *rx_buf, uint16_t buf_len);
void drf1665_drv_cmd_write_param(void);

// 远程读模块参数指令和响应解析
int drf1665_parse_remote_read_reply(uint8_t *rx_buf, uint16_t buf_len, APP_DRF1665_REMOTE_PARAM_T *remote_param);
void drf1665_drv_cmd_remote_read_param(uint16_t short_addr);

// 远程写模块参数指令和响应解析
int drf1665_parse_remote_write_reply(uint8_t *rx_buf, uint16_t buf_len, uint16_t *resp_short_addr);
void drf1665_drv_cmd_remote_write_param(APP_DRF1665_REMOTE_PARAM_T *param);

// 远程复位指令和响应解析
int drf1665_parse_remote_reset_reply(uint8_t *rx_buf, uint16_t buf_len, uint16_t *resp_short_addr);
void drf1665_drv_cmd_remote_reset(uint16_t remote_short_addr);

// 模块电源初始化
void drf1665_drv_gpio_init(void);

void drf1665_drv_wakeup(void);

void drf1665_drv_cmd_send_test_data(void);
#ifdef __cplusplus
}
#endif

#endif // _drf1665_drv_h_