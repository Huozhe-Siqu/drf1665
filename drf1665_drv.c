/*
 * @Author: 苏俊
 * @Date: 2025-09-25 10:20:22
 * @LastEditors: 苏俊
 * @LastEditTime: 2025-09-30 12:04:37
 * @FilePath: \pet\examples\ble\ble_uart_server\application\app_lora\drf1665_drv.c
 * @Description: 
 * 
 * Copyright (c) 2025 by ${苏俊}, All Rights Reserved. 
 */
#include "drf1665_drv.h"
#include "drf1665_uart.h"
/**
 * @brief 计算数据缓冲区的CRC8校验值
 * 
 * 该函数通过简单的累加方式计算指定长度数据缓冲区的CRC8校验值
 * 
 * @param p 指向数据缓冲区的指针
 * @param len 数据缓冲区的长度
 * @return 计算得到的CRC8校验值
 */
static uint8_t drf1665_drv_crc8(uint8_t *p, uint16_t len)
{
    uint8_t crc = 0;
    // 逐字节累加计算CRC值
    while (len--) 
    {
        crc += *p++;
    }
    return crc;
}

#if DRF1665_DRV_PRINT_PARAM_ENABLED
// 辅助函数:获取传输模式描述
static const char* drf1665_get_transmit_mode_desc(uint8_t mode) 
{
    switch (mode) 
    {
        case DRF1665_TRANSMIT_MODE_TRANSPARENT: return "透明传输(DRF1665_TRANSMIT_MODE_TRANSPARENT)";
        case DRF1665_TRANSMIT_MODE_CUSTOM_ADDR: return "透传+自定义地址(DRF1665_TRANSMIT_MODE_CUSTOM_ADDR)";
        case DRF1665_TRANSMIT_MODE_SHORT_ADDR:  return "透传+短地址(DRF1665_TRANSMIT_MODE_SHORT_ADDR)";
        case DRF1665_TRANSMIT_MODE_MAC_ADDR:    return "透传+MAC地址(DRF1665_TRANSMIT_MODE_MAC_ADDR)";
        case DRF1665_TRANSMIT_MODE_N_TO_N:      return "N-N透传(DRF1665_TRANSMIT_MODE_N_TO_N)";
        default: return "未知传输模式";
    }
}

// 辅助函数:获取波特率描述
static const char* drf1665_get_baudrate_desc(uint8_t baud) 
{
    switch (baud) 
    {
        case DRF1665_BAUDRATE_2400:  return "2400 bps(DRF1665_BAUDRATE_2400)";
        case DRF1665_BAUDRATE_4800:  return "4800 bps(DRF1665_BAUDRATE_4800)";
        case DRF1665_BAUDRATE_9600:  return "9600 bps(DRF1665_BAUDRATE_9600)";
        case DRF1665_BAUDRATE_19200: return "19200 bps(DRF1665_BAUDRATE_19200)";
        case DRF1665_BAUDRATE_38400: return "38400 bps(DRF1665_BAUDRATE_38400)";
        case DRF1665_BAUDRATE_57600: return "57600 bps(DRF1665_BAUDRATE_57600)";
        case DRF1665_BAUDRATE_115200:return "115200 bps(DRF1665_BAUDRATE_115200)";
        default: return "未知波特率";
    }
}

// 辅助函数:获取LoRa参数描述
static const char* drf1665_get_lora_param_desc(uint8_t param) 
{
    switch (param) 
    {
        case DRF1665_LORA_PARAM_SF12: return "SF=12(扩频因子=4096)(DRF1665_LORA_PARAM_SF12)";
        case DRF1665_LORA_PARAM_SF11: return "SF=11(扩频因子=2048)(DRF1665_LORA_PARAM_SF11)";
        case DRF1665_LORA_PARAM_SF10: return "SF=10(扩频因子=1024)(DRF1665_LORA_PARAM_SF10)";
        case DRF1665_LORA_PARAM_SF9:  return "SF=9(扩频因子=512)(DRF1665_LORA_PARAM_SF9)";
        case DRF1665_LORA_PARAM_SF8:  return "SF=8(扩频因子=256)(DRF1665_LORA_PARAM_SF8)";
        case DRF1665_LORA_PARAM_SF7:  return "SF=7(扩频因子=128)(DRF1665_LORA_PARAM_SF7)";
        case DRF1665_LORA_PARAM_SF6:  return "SF=6(扩频因子=64)(DRF1665_LORA_PARAM_SF6)";
        case DRF1665_LORA_PARAM_SF5:  return "SF=5(扩频因子=32)(DRF1665_LORA_PARAM_SF5)";
        case DRF1665_LORA_PARAM_FSK:  return "FSK模式(DataRate=250Kbps)(DRF1665_LORA_PARAM_FSK)";
        default: return "未知LoRa参数";
    }
}

// 辅助函数:获取校验位描述
static const char* drf1665_get_parity_desc(uint8_t parity) 
{
    switch (parity) 
    {
        case 0x01: return "无校验";
        case 0x02: return "奇校验";
        case 0x03: return "偶校验";
        default: return "未知校验位";
    }
}

// 辅助函数:获取节点类型描述
static const char* drf1665_get_node_type_desc(uint8_t type) 
{
    switch (type) 
    {
        case 0x01: return "协调器(Coordinator)";
        case 0x02: return "路由器(Router)";
        case 0x03: return "终端节点(End Device)";
        default: return "未知节点类型";
    }
}

// 辅助函数:获取数据位描述(0x01表示8位)
const char* drf1665_get_data_bits_desc(uint8_t data_bits) 
{
    switch (data_bits) 
    {
        case 0x01: return "8位";
        default: return "未知位数";
    }
}

// 辅助函数:获取停止位描述(假设0x01表示1位,根据常见规则补充)
const char* drf1665_get_stop_bits_desc(uint8_t stop_bits) 
{
    switch (stop_bits) 
    {
        case 0x01: return "1位";
        default: return "未知位数";
    }
}

/**
 * @brief 打印读取到的模块参数(结合枚举显示文字描述)
 * @param param 已解析的模块参数结构体
 */
static void drf1665_print_param(APP_DRF1665_RUN_PARAM_T *param) 
{
    if (param == NULL) 
    {
        APP_DRF1665_LOG_I("模块参数为空,打印失败");
        return;
    }

    // 基础参数(X4 ~ X27)
    APP_DRF1665_LOG_I("===== 基础参数(X4 ~ X27) =====");
    APP_DRF1665_LOG_I("节点类型(node_type): 0x%02X → %s", 
          param->node_type, drf1665_get_node_type_desc(param->node_type));
    APP_DRF1665_LOG_I("PAN ID(pan_id): 0x%04X", param->pan_id);
    APP_DRF1665_LOG_I("频道(channel): 0x%02X", param->channel);
    APP_DRF1665_LOG_I("传输模式(transmit_mode): 0x%02X → %s", 
          param->transmit_mode, drf1665_get_transmit_mode_desc(param->transmit_mode));
    APP_DRF1665_LOG_I("自定义地址(custom_addr): 0x%04X", param->custom_addr);
    APP_DRF1665_LOG_I("保留值1(reserved1): 0x%04X", param->reserved1);
    APP_DRF1665_LOG_I("波特率(baud_rate): 0x%02X → %s", 
          param->baud_rate, drf1665_get_baudrate_desc(param->baud_rate));
    APP_DRF1665_LOG_I("数据位(data_bits): 0x%02X(%d位)", param->data_bits, param->data_bits + 7);  // 假设01对应8位
    APP_DRF1665_LOG_I("停止位(stop_bits): 0x%02X(%d位)", param->stop_bits, param->stop_bits);  // 假设01对应1位
    APP_DRF1665_LOG_I("校验位(parity): 0x%02X → %s", 
          param->parity, drf1665_get_parity_desc(param->parity));
    APP_DRF1665_LOG_I("保留值2(reserved2): 0x%04X", param->reserved2);
    APP_DRF1665_LOG_I("天线选择(antenna_sel): 0x%02X", param->antenna_sel);
    APP_DRF1665_LOG_I("MAC地址(mac_addr): 0x%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X",
          param->mac_addr[0], param->mac_addr[1], param->mac_addr[2], param->mac_addr[3],
          param->mac_addr[4], param->mac_addr[5], param->mac_addr[6], param->mac_addr[7]);
    APP_DRF1665_LOG_I("短地址(short_addr): 0x%04X", param->short_addr);

    // 从模块预设参数(X28 ~ X43)
    APP_DRF1665_LOG_I("\n===== 从模块预设参数(X28 ~ X43) =====");
    APP_DRF1665_LOG_I("从模块节点类型(slave_node_type): 0x%02X → %s", 
          param->slave_node_type, drf1665_get_node_type_desc(param->slave_node_type));
    APP_DRF1665_LOG_I("从模块PAN ID(slave_pan_id): 0x%04X", param->slave_pan_id);
    APP_DRF1665_LOG_I("从模块频道(slave_channel): 0x%02X", param->slave_channel);
    APP_DRF1665_LOG_I("从模块传输模式(slave_transmit_mode): 0x%02X → %s", 
          param->slave_transmit_mode, drf1665_get_transmit_mode_desc(param->slave_transmit_mode));
    APP_DRF1665_LOG_I("从模块自定义地址(slave_custom_addr): 0x%04X", param->slave_custom_addr);
    APP_DRF1665_LOG_I("从模块保留值1(slave_reserved1): 0x%04X", param->slave_reserved1);
    APP_DRF1665_LOG_I("从模块波特率(slave_baud_rate): 0x%02X → %s", 
          param->slave_baud_rate, drf1665_get_baudrate_desc(param->slave_baud_rate));
    APP_DRF1665_LOG_I("从模块数据位(slave_data_bits): 0x%02X(%d位)", 
          param->slave_data_bits, param->slave_data_bits + 7);
    APP_DRF1665_LOG_I("从模块停止位(slave_stop_bits): 0x%02X(%d位)", 
          param->slave_stop_bits, param->slave_stop_bits);
    APP_DRF1665_LOG_I("从模块校验位(slave_parity): 0x%02X → %s", 
          param->slave_parity, drf1665_get_parity_desc(param->slave_parity));
    APP_DRF1665_LOG_I("从模块保留值2(slave_reserved2): 0x%04X", param->slave_reserved2);
    APP_DRF1665_LOG_I("从模块天线选择(slave_antenna_sel): 0x%02X", param->slave_antenna_sel);

    // 当前模块参数(X44 ~ X50)
    APP_DRF1665_LOG_I("\n===== 当前模块参数(X44 ~ X50) =====");
    APP_DRF1665_LOG_I("保留值3(reserved3): 0x%02X", param->reserved3);
    APP_DRF1665_LOG_I("是否加密(is_encrypted): 0x%02X → %s", 
          param->is_encrypted, (param->is_encrypted == 0x01) ? "未加密" : "已加密");
    APP_DRF1665_LOG_I("密码(password): 0x%08X", param->password);
    APP_DRF1665_LOG_I("LoRa参数(lora_param): 0x%02X → %s", 
          param->lora_param, drf1665_get_lora_param_desc(param->lora_param));
}

/**
 * @brief 打印远程读取到的模块参数
 * @param remote_param 已解析的远程模块参数结构体(APP_DRF1665_REMOTE_PARAM_T)
 */
void drf1665_print_remote_param(APP_DRF1665_REMOTE_PARAM_T *remote_param)
{
    if (remote_param == NULL) 
    {
        APP_DRF1665_LOG_I("远程模块参数为空,打印失败");
        return;
    }

    // 远程模块基本信息
    APP_DRF1665_LOG_I("===== 远程模块参数(短地址:0x%04X) =====", remote_param->remote_short_addr);

    // 详细参数(结合枚举描述)
    APP_DRF1665_LOG_I("节点类型(node_type): 0x%02X → %s", 
          remote_param->node_type, drf1665_get_node_type_desc(remote_param->node_type));
    APP_DRF1665_LOG_I("PAN ID(pan_id): 0x%04X", remote_param->pan_id);
    APP_DRF1665_LOG_I("频道(channel): 0x%02X", remote_param->channel);
    APP_DRF1665_LOG_I("传输模式(transmit_mode): 0x%02X → %s", 
          remote_param->transmit_mode, drf1665_get_transmit_mode_desc(remote_param->transmit_mode));
    APP_DRF1665_LOG_I("自定义地址(custom_addr): 0x%04X", remote_param->custom_addr);
    APP_DRF1665_LOG_I("波特率(baud_rate): 0x%02X → %s", 
          remote_param->baud_rate, drf1665_get_baudrate_desc(remote_param->baud_rate));
    APP_DRF1665_LOG_I("数据位(data_bits): 0x%02X → %s", 
          remote_param->data_bits, drf1665_get_data_bits_desc(remote_param->data_bits));
    APP_DRF1665_LOG_I("停止位(stop_bits): 0x%02X → %s", 
          remote_param->stop_bits, drf1665_get_stop_bits_desc(remote_param->stop_bits));
    APP_DRF1665_LOG_I("校验位(parity): 0x%02X → %s", 
          remote_param->parity, drf1665_get_parity_desc(remote_param->parity));
    APP_DRF1665_LOG_I("LoRa参数(lora_param): 0x%02X → %s", 
          remote_param->lora_param, drf1665_get_lora_param_desc(remote_param->lora_param));
}
#endif

/**
 * @brief 解析“读取模块参数指令”的回复数据
 * @param rx_buf 接收缓冲区(需包含完整回复帧:包头、长度、数据、校验和)
 * @param buf_len 接收缓冲区长度
 * @param param 输出参数:解析后的数据将填充到该结构体
 * @return 0: 解析成功；负数: 解析失败(错误类型见注释)
 */
int drf1665_parse_read_param_reply(uint8_t *rx_buf, uint16_t buf_len, APP_DRF1665_RUN_PARAM_T *param)
{
    // 1. 检查包头
    if (buf_len < 4 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1; // 包头错误或缓冲区过短
    }

    // 2. 解析数据长度与指令状态
    uint8_t data_len = rx_buf[1];
    DRF1665_CMD_STATUS_T status = (DRF1665_CMD_STATUS_T)rx_buf[2];

    // 检查总长度是否足够(包头(1) + 数据长度(1) + 状态(1) + 校验和(1) + 数据内容(data_len))
    if (buf_len < data_len + 4) 
    {
        return -2;  // 数据长度不足
    }

    // 3. 检查指令执行状态
    if (status != DRF1665_CMD_STATUS_SUCCESS) 
    {
        return status; // 直接返回错误状态(如失败、禁止设置)
    }

    // 4. 检查指令码是否匹配
    if (rx_buf[3] != DRF1665_DRV_CMD_READ_MODULE_PARAM) 
    {
        return -3; // 指令码不匹配
    }

    // 第5个字节固定

    // 5. 从第6字节开始解析参数(索引从5开始)
    uint16_t idx = 5;

    // 逐字段解析(严格按表格参数顺序与长度)
    // ---- 基础参数(X4 ~ X27) ----
    param->node_type = rx_buf[idx++];

    if (idx + 1 > data_len + 3) return -4; // 确保PAN ID有2字节
    param->pan_id = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    param->channel = rx_buf[idx++];
    param->transmit_mode = rx_buf[idx++];

    if (idx + 1 > data_len + 3) return -5; // 确保自定义地址有2字节
    param->custom_addr = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    if (idx + 1 > data_len + 3) return -6; // 确保保留值1有2字节
    param->reserved1 = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    param->baud_rate = rx_buf[idx++];
    param->data_bits = rx_buf[idx++];
    param->stop_bits = rx_buf[idx++];
    param->parity = rx_buf[idx++];

    if (idx + 1 > data_len + 3) return -7; // 确保保留值2有2字节
    param->reserved2 = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    param->antenna_sel = rx_buf[idx++];

    if (idx + 7 > data_len + 3) return -8; // 确保MAC地址有8字节
    memcpy(param->mac_addr, &rx_buf[idx], 8);
    idx += 8;
    // 通过MAC获取短地址,为MAC地址的第6个字节和第8个字节的组合
    param->short_addr = (param->mac_addr[5] << 8) | param->mac_addr[7];

    // ---- 从模块预设参数(X28 ~ X43) ----
    param->slave_node_type = rx_buf[idx++];

    if (idx + 1 > data_len + 3) return -9; // 确保从模块PAN ID有2字节
    param->slave_pan_id = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    param->slave_channel = rx_buf[idx++];
    param->slave_transmit_mode = rx_buf[idx++];

    if (idx + 1 > data_len + 3) return -10; // 确保从模块自定义地址有2字节
    param->slave_custom_addr = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    if (idx + 1 > data_len + 3) return -11; // 确保从模块保留值1有2字节
    param->slave_reserved1 = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    param->slave_baud_rate = rx_buf[idx++];
    param->slave_data_bits = rx_buf[idx++];
    param->slave_stop_bits = rx_buf[idx++];
    param->slave_parity = rx_buf[idx++];

    if (idx + 1 > data_len + 3) return -12; // 确保从模块保留值2有2字节
    param->slave_reserved2 = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    param->slave_antenna_sel = rx_buf[idx++];

    // ---- 当前模块参数(X44 ~ X50) ----
    param->reserved3 = rx_buf[idx++];
    param->is_encrypted = rx_buf[idx++];

    if (idx + 3 > data_len + 3) return -13; // 确保密码有4字节
    param->password = (rx_buf[idx] << 24) | (rx_buf[idx + 1] << 16) | 
                      (rx_buf[idx + 2] << 8) | rx_buf[idx + 3];
    idx += 4;

    if (idx > data_len + 3) return -14; // 确保LoRa参数有1字节
    param->lora_param = rx_buf[idx++];

    // 校验和验证(最后1字节为校验和,是前面所有字节的累加和低8位)
    uint8_t checksum = rx_buf[buf_len - 1];  // 校验和位置:最后一个字节
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if ((calc_sum & 0xFF) != checksum) 
    {
        return -15;  // 校验和错误
    }

#if DRF1665_DRV_PRINT_PARAM_ENABLED
    // 打印所有参数
    drf1665_print_param(param);
#endif

    return 0; // 解析成功
}

/**
 * @brief 读取DRF1665模块参数
 * 
 * 该函数用于向DRF1665无线模块发送读取模块参数的指令,
 * 包括构建指令帧、计算校验和、发送指令等操作。
 * 
 * @param 无
 * 
 * @return 无
 */
void drf1665_drv_cmd_read_module_param(void)
{
    // 设置当前设置指令为连接模块指令
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_READ_MODULE_PARAM;

    // 构建指令帧
    uint8_t cmd_buf[7] = {DRF1665_DRV_TX_HEADER, 0x03, DRF1665_DRV_CMD_READ_MODULE_PARAM, 0};

    // 复制固定数据
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 计算校验和
    cmd_buf[6] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 打印指令帧
    LOG_HEX(cmd_buf,sizeof(cmd_buf));

    // 发送指令帧
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清空当前设置指令
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析“连接模块指令”的回复数据
 * @param rx_buf 接收缓冲区(包含完整回复帧:包头+长度+状态+指令码+固定数据+参数+校验和)
 * @param buf_len 接收缓冲区长度
 * @param param 输出参数:解析后的连接参数将填充到该结构体
 * @return 0: 解析成功；负数: 解析失败(错误类型见注释)；非负数: 指令执行状态(如失败、禁止)
 */
int drf1665_parse_connect_reply(uint8_t *rx_buf, uint16_t buf_len, APP_DRF1665_RUN_PARAM_T *param)
{
    // 1. 检查包头和缓冲区最小长度(至少包含:包头+长度+状态+指令码)
    if (buf_len < 4 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1;  // 包头错误或缓冲区过短
    }

    // 2. 解析数据长度和指令状态
    uint8_t data_len = rx_buf[1];  // 回复数据总长度(不含包头+长度+状态+校验和)
    DRF1665_CMD_STATUS_T status = (DRF1665_CMD_STATUS_T)rx_buf[2];

    // 检查总长度是否足够(包头(1) + 数据长度(1) + 状态(1) + 校验和(1) + 数据内容(data_len))
    if (buf_len < data_len + 4) 
    {
        return -2;  // 数据长度不足
    }

    // 3. 检查指令执行状态(非成功状态直接返回)
    if (status != DRF1665_CMD_STATUS_SUCCESS) 
    {
        return status;  // 返回失败/禁止状态
    }

    // 4. 检查指令码是否匹配(必须是“连接模块”指令)
    if (rx_buf[3] != DRF1665_DRV_CMD_CONNECT_MODULE) 
    {
        return -3;  // 指令码不匹配
    }

    // 5. 解析固定数据段(0x44 0x54 0x4B)
    uint16_t idx = 4;  // 从第4字节开始为固定数据+参数
    if (idx + 2 >= buf_len + 1) 
    {  
        // 固定数据占3字节,需确保索引不越界
        return -4;  // 固定数据段不完整
    }
    // 逐字节比较固定数据(使用宏定义的数组)
    for (uint8_t i = 0; i < 3; i++) 
    {
        if (rx_buf[idx + i] != DRF1665_DRV_CMD_FIX_DATA[i]) 
        {
            return -5;  // 固定数据不匹配
        }
    }
    idx += 3;  // 跳过固定数据段

    // 6. 解析模块参数(模块种类+固件版本)
    if (idx + 1 >= buf_len + 1) 
    {  
        // 需至少2字节参数(模块类型+固件版本)
        return -6;  // 参数不完整
    }
    param->module_type = rx_buf[idx++];       // 提取模块种类
    param->firmware_version = rx_buf[idx++];  // 提取固件版本号

    // 7. 校验和验证(最后1字节为校验和,是前面所有字节的累加和低8位)
    uint8_t checksum = rx_buf[buf_len - 1];  // 校验和位置:最后一个字节
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if ((calc_sum & 0xFF) != checksum) 
    {
        return -7;  // 校验和错误
    }

    return 0;  // 解析成功
}

/**
 * @brief 连接DRF1665模块驱动指令函数
 * @details 该函数用于向DRF1665模块发送连接指令,构建完整的指令帧并进行通信
 * @param 无
 * @return 无
 */
void drf1665_drv_cmd_conn_module(void)
{
    // 设置当前设置指令为连接模块指令
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_CONNECT_MODULE;

    // 构建指令帧
    uint8_t cmd_buf[7] = {DRF1665_DRV_TX_HEADER, 0x03, DRF1665_DRV_CMD_CONNECT_MODULE, 0};

    // 复制固定数据到指令帧
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 计算并填充校验和
    cmd_buf[6] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 打印指令帧内容用于调试
    LOG_HEX(cmd_buf,sizeof(cmd_buf));

    // 发送AT指令帧,超时时间为2000ms
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清空当前设置指令
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析“模块重启指令”的回复数据
 * @param rx_buf 接收缓冲区(完整回复帧)
 * @param buf_len 接收缓冲区长度
 * @return 0: 解析成功；负数: 解析失败；非负数: 指令执行状态
 */
int drf1665_parse_module_reset_reply(uint8_t *rx_buf, uint16_t buf_len)
{
    // 1. 校验包头和最小长度(至少包含:包头+长度+状态+指令码+固定数据+校验和,共7字节)
    if (buf_len < 7 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1;  // 包头错误或缓冲区过短
    }

    // 2. 解析数据长度和指令状态
    uint8_t data_len = rx_buf[1];  // 数据长度(指令码+固定数据的总长度)
    DRF1665_CMD_STATUS_T status = (DRF1665_CMD_STATUS_T)rx_buf[2];

    // 检查总长度是否足够(包头+长度+数据内容+校验和)
    if (buf_len < data_len + 4) 
    { 
        return -2;  // 数据长度不足
    }

    // 3. 检查指令执行状态(非成功状态直接返回)
    if (status != DRF1665_CMD_STATUS_SUCCESS) 
    {
        return status;  // 返回失败/禁止状态
    }

    // 4. 校验指令码是否匹配(必须是“模块重启”指令)
    if (rx_buf[3] != DRF1665_DRV_CMD_MODULE_RESET) 
    {
        return -3;  // 指令码不匹配
    }

    // 5. 校验固定数据段(44 54 4B)
    uint16_t idx = 4;  // 固定数据起始索引
    if (idx + 2 >= buf_len) 
    {  
        // 检查固定数据是否完整(3字节)
        return -4;  // 固定数据段不完整
    }
    if (memcmp(&rx_buf[idx], DRF1665_DRV_CMD_FIX_DATA, 3) != 0) 
    {
        return -5;  // 固定数据不匹配
    }

    // 6. 校验和验证(使用已实现的crc8函数,校验前n-1字节)
    uint8_t checksum = rx_buf[buf_len - 1];  // 回复帧最后1字节为校验和
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        return -6;  // 校验和错误
    }

    APP_DRF1665_LOG_I("模块重启指令执行成功");
    return 0;  // 解析成功
}

/**
 * @brief DRF1665驱动模块重启指令函数
 * @details 该函数用于向DRF1665模块发送重启指令,构建完整的AT指令帧并发送
 * @param 无
 * @return 无
 */
void drf1665_drv_cmd_module_reset(void)
{
    // 标记当前执行的指令为"模块重启"
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_MODULE_RESET;

    // 构建指令帧,总长度7字节:包头(1) + 数据长度(1) + 指令码(1) + 固定数据(3) + 校验和(1)
    uint8_t cmd_buf[7] = {DRF1665_DRV_TX_HEADER, 0x03, DRF1665_DRV_CMD_MODULE_RESET, 0};

    // 复制固定数据段到指令帧
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 计算并填充校验和
    cmd_buf[6] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送指令,超时时间2000ms
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清空当前指令标识
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析DRF1665模块的远程读取参数应答数据包
 * 
 * 该函数用于解析从DRF1665模块接收到的远程读取参数命令的应答数据,
 * 并将解析出的参数填充到指定的结构体中。
 *
 * @param rx_buf       接收数据缓冲区指针
 * @param buf_len      接收数据缓冲区长度
 * @param remote_param 用于存储解析出的远程参数的结构体指针
 *
 * @return 
 *     - 0: 解析成功
 *     - -1: 数据包头错误或长度不足
 *     - -2: 数据长度字段与实际长度不匹配
 *     - 其他负数: 指令执行失败或校验错误(具体错误码由状态字段或校验返回)
 *     - -3: 指令码不匹配
 *     - -6~-16: 解析各参数时索引越界错误
 *     - -17: 校验和错误
 */
int drf1665_parse_remote_read_reply(uint8_t *rx_buf, uint16_t buf_len, APP_DRF1665_REMOTE_PARAM_T *remote_param)
{
    // 1. 校验包头和最小长度
    if (buf_len < 16 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1;  // 包头错误或长度不足
    }

    // 2. 解析数据长度和指令状态
    uint8_t data_len = rx_buf[1];
    DRF1665_CMD_STATUS_T status = (DRF1665_CMD_STATUS_T)rx_buf[2];

    // 检查总长度是否足够容纳数据部分和尾部校验
    if (buf_len < data_len + 4) 
    {
        return -2;  // 数据长度不足
    }

    // 3. 检查指令执行状态
    if (status != DRF1665_CMD_STATUS_SUCCESS) 
    {
        return status;
    }

    // 4. 校验指令码是否为远程读取参数命令
    if (rx_buf[3] != DRF1665_DRV_CMD_REMOTE_READ_PARAM) 
    {
        return -3;  // 指令码不匹配
    }

    // 5. 初始化参数解析起始位置
    uint16_t idx = 4;

    // 6. 解析短地址(2字节,大端)
    if (idx + 1 >= buf_len) return -6;
    remote_param->remote_short_addr = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    // 7. 依次解析各参数字段
    if (idx >= buf_len) return -7;
    remote_param->node_type = rx_buf[idx++];

    if (idx + 1 >= buf_len) return -8;
    remote_param->pan_id = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    if (idx >= buf_len) return -9;
    remote_param->channel = rx_buf[idx++];

    if (idx >= buf_len) return -10;
    remote_param->transmit_mode = rx_buf[idx++];

    if (idx + 1 >= buf_len) return -11;
    remote_param->custom_addr = (rx_buf[idx] << 8) | rx_buf[idx + 1];
    idx += 2;

    if (idx >= buf_len) return -12;
    remote_param->baud_rate = rx_buf[idx++];

    if (idx >= buf_len) return -13;
    remote_param->data_bits = rx_buf[idx++];

    if (idx >= buf_len) return -14;
    remote_param->stop_bits = rx_buf[idx++];

    if (idx >= buf_len) return -15;
    remote_param->parity = rx_buf[idx++];

    if (idx >= buf_len) return -16;
    remote_param->lora_param = rx_buf[idx++];

    // 8. 校验和验证(使用你的crc8函数)
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) {
        return -17;  // 校验和错误
    }

#if DRF1665_DRV_PRINT_PARAM_ENABLED
    drf1665_print_remote_param(remote_param);
#endif

    return 0;
}

/**
 * @brief 向远程模块发送读取参数指令(仅协调器可执行)
 * 
 * 该函数用于向指定短地址的远程模块发送读取参数的指令,
 * 仅当本节点为协调器时才允许执行。指令通过AT命令帧发送,
 * 包含固定数据段和目标模块的短地址。
 *
 * @param short_addr 目标远程模块的短地址(大端模式传输)
 * 
 * @return 无返回值
 */
void drf1665_drv_cmd_remote_read_param(uint16_t short_addr)
{
    // 只对coordinator模块执行
    if (app_drf1665_run_param.node_type != DRF1665_NODE_TYPE_COORDINATOR) 
    {
        APP_DRF1665_LOG_E("当前节点不是协调器");
        return;
    }

    // 标记当前正在执行的指令类型
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_REMOTE_READ_PARAM;

    // 构建指令帧(总长度9字节:包头+长度+指令码+固定数据+短地址+校验和)
    uint8_t cmd_buf[9] = {DRF1665_DRV_TX_HEADER, 0x05, DRF1665_DRV_CMD_REMOTE_READ_PARAM, 0};

    // 填充固定数据段
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, DRF1665_FIX_DATA_LEN);

    // 填充远程模块短地址(大端模式)
    cmd_buf[6] = (short_addr >> 8) & 0xFF;
    cmd_buf[7] = short_addr & 0xFF;

    // 计算校验和(使用你的crc8函数)
    cmd_buf[8] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧(仅传缓冲区和长度,无前缀字符串)
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送构建好的AT指令帧,并设置超时时间为5000ms
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 5000);

    // 清除当前指令标记,表示指令执行完成
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析模块进入低功耗模式的回复数据包
 * 
 * 该函数用于校验并解析来自DRF1665模块的进入低功耗模式指令的应答数据,
 * 并根据协议判断执行是否成功。
 *
 * @param rx_buf 指向接收数据缓冲区的指针
 * @param buf_len 接收数据缓冲区的长度
 * @return int 解析结果状态码:
 *             - 0: 成功进入低功耗模式
 *             - -1: 数据包头错误或长度不足
 *             - -2: 模块执行失败
 *             - -3: 回复状态未知
 *             - -4: 指令码不匹配
 *             - -5: 固定数据段不匹配
 *             - -6: 校验和错误
 */
int drf1665_parse_enter_low_power_reply(uint8_t *rx_buf, uint16_t buf_len)
{
    // 1. 校验包头与最小长度
    if (buf_len < 7 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1; // 包头错误或长度不足
    }

    // 2. 解析核心状态(0x0A成功,0x0B失败)
    uint8_t status = rx_buf[2];
    if (status == 0x0A) 
    {
        APP_DRF1665_LOG_I("模块进入低功耗模式成功");
        return 0;  // 解析成功且执行成功
    } 
    else if (status == 0x0B)
    {
        APP_DRF1665_LOG_E("模块进入低功耗模式失败");
        return -2; // 执行失败
    } 
    else 
    {
        LOG_W("未知回复状态: 0x%02X", status);
        return -3; // 未知状态
    }

    // 3. 冗余校验指令码(确保是目标指令的回复)
    if (rx_buf[3] != DRF1665_DRV_CMD_ENTER_LOW_POWER) 
    {
        return -4; // 指令码不匹配
    }

    // 4. 校验固定数据段(44 54 4B)
    if (memcmp(&rx_buf[4], DRF1665_DRV_CMD_FIX_DATA, 3) != 0) 
    {
        return -5; // 固定数据不匹配
    }

    // 5. 校验和验证(前面所有字节之和取低8位)
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if ((calc_sum & 0xFF) != checksum) 
    {
        return -6; // 校验和错误
    }
}

/**
 * @brief 进入低功耗模式指令函数
 * 
 * 该函数用于向DRF1665模块发送进入低功耗模式的指令,
 * 包括构建指令帧、计算校验和、发送指令等操作。
 * 
 * @param 无
 * @return 无
 */
void drf1665_drv_cmd_enter_low_power(void)
{
    // 标记当前执行的指令为"设定低功耗"
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_ENTER_LOW_POWER;

    // 构建指令帧,格式为:FC 03 09 44 54 4B XY
    // 其中FC为帧头,03为数据长度,09为指令类型,44 54 4B为固定数据,XY为校验和
    uint8_t cmd_buf[7] = {DRF1665_DRV_TX_HEADER, 0x03, DRF1665_DRV_CMD_ENTER_LOW_POWER, 0};

    // 复制固定数据段(44 54 4B)到指令帧中
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 计算和校验,对前6字节进行CRC8计算,结果存入最后一位
    cmd_buf[6] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧内容,用于验证指令格式正确性
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送AT指令,设置2000ms超时时间以确保指令执行完成
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清除指令标记,表示当前无指令正在执行
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析模块进入配网状态的回复数据包
 *
 * 该函数用于解析DRF1665模块在接收到进入配网命令后的响应数据。  
 * 数据格式需满足协议要求,包括包头、状态码、指令码、固定字段及校验和等部分。
 *
 * @param[in] rx_buf   接收数据缓冲区指针,指向待解析的数据包
 * @param[in] buf_len  接收数据缓冲区长度,表示数据包总字节数
 *
 * @return 
 *     -  0 : 解析成功且模块已成功进入配网状态
 *     - -1 : 包头错误或数据长度不足
 *     - -2 : 模块执行进入配网操作失败
 *     - -3 : 回复中包含未知的状态码
 *     - -4 : 指令码不匹配,不是预期的进入配网命令回复
 *     - -5 : 固定数据段内容不符合预期
 *     - -6 : 校验和验证失败
 */
int drf1665_parse_enter_networking_reply(uint8_t *rx_buf, uint16_t buf_len)
{
    // 1. 校验包头与最小长度是否符合基本要求
    if (buf_len < 7 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1; // 包头错误或长度不足
    }

    // 2. 解析并判断核心状态码:0x0A 表示成功,0x0B 表示失败
    uint8_t status = rx_buf[2];
    if (status == 0x0A) 
    {
        APP_DRF1665_LOG_I("模块进入配网状态成功(主模块30秒后自动退出,从模块入网后/最长30秒退出)");
        return 0;  // 解析成功且执行成功
    } 
    else if (status == 0x0B) 
    {
        APP_DRF1665_LOG_E("模块进入配网状态失败");
        return -2; // 执行失败
    } 
    else 
    {
        LOG_W("未知回复状态: 0x%02X", status);
        return -3; // 未知状态
    }

    // 3. 冗余校验指令码,确认当前回复确实来自“进入配网”命令
    if (rx_buf[3] != DRF1665_DRV_CMD_ENTER_NETWORKING) 
    {
        return -4; // 指令码不匹配
    }

    // 4. 验证固定数据字段是否为预设值 "DTK"
    if (memcmp(&rx_buf[4], DRF1665_DRV_CMD_FIX_DATA, 3) != 0) 
    {
        return -5; // 固定数据不匹配
    }

    // 5. 进行 CRC8 校验和验证,确保数据完整性
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        return -6; // 校验和错误
    }
}

/**
 * @brief 进入配网模式指令函数
 * 
 * 该函数用于向DRF1665模块发送进入配网模式的指令,
 * 通过构建特定格式的指令帧并发送给模块执行。
 * 
 * 指令帧格式:FC 03 0C 44 54 4B XY
 * 其中FC为帧头,03为数据长度,0C为指令码,
 * 44 54 4B为固定数据段,XY为CRC8校验值
 * 
 * @param 无
 * @return 无
 */
void drf1665_drv_cmd_enter_networking(void)
{
    // 标记当前执行的指令为"设定配网状态"
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_ENTER_NETWORKING;

    // 构建指令帧(格式:FC 03 0C 44 54 4B XY)
    uint8_t cmd_buf[7] = {DRF1665_DRV_TX_HEADER, 0x03, DRF1665_DRV_CMD_ENTER_NETWORKING, 0};

    // 复制固定数据段(44 54 4B)
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 计算校验和(使用drf1665_drv_crc8,校验前6字节)
    cmd_buf[6] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送指令(超时2000ms)
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清除指令标记
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析设定发射信号强度的回复数据
 * @param rx_buf 接收缓冲区(完整回复帧)
 * @param buf_len 接收缓冲区长度
 * @param actual_tx_power 输出参数:实际生效的信号强度值(可能为设定值或默认值)
 * @return 0: 参数正确且写入成功；-2: 参数超范围(已设为默认值)；负数: 解析失败
 */
int drf1665_parse_set_tx_power_reply(uint8_t *rx_buf, uint16_t buf_len, uint8_t *actual_tx_power)
{
    // 1. 校验包头与最小长度
    if (buf_len < 9 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1; // 包头错误或长度不足
    }

    // 2. 解析核心状态与实际参数
    uint8_t status = rx_buf[2];
    *actual_tx_power = rx_buf[4]; // 提取实际生效的信号强度值

    if (status == 0x0A) 
    {
        APP_DRF1665_LOG_I("发射信号强度设定成功,实际值:0x%02X(写入后需重启生效)", *actual_tx_power);
        return 0;  // 参数正确,写入成功
    } 
    else if (status == 0x0C) 
    {
        LOG_W("发射信号强度参数超范围,已设为默认值:0x%02X(写入后需重启生效)", *actual_tx_power);
        return -2; // 参数超范围,设为默认值后写入成功
    } 
    else 
    {
        APP_DRF1665_LOG_E("未知回复状态: 0x%02X", status);
        return -3; // 未知状态
    }

    // 3. 冗余校验指令码(确保是目标指令的回复)
    if (rx_buf[3] != DRF1665_DRV_CMD_SET_TX_POWER) 
    {
        return -4; // 指令码不匹配
    }

    // 4. 校验固定数据段(44 54 4B)
    if (memcmp(&rx_buf[5], DRF1665_DRV_CMD_FIX_DATA, 3) != 0) 
    {
        return -5; // 固定数据不匹配
    }

    // 5. 校验和验证(使用drf1665_drv_crc8,校验前n-1字节)
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        return -6; // 校验和错误
    }
}

/**
 * @brief 发送设定模块发射信号强度指令
 * @param tx_power 设定的信号强度值(1字节,如示例中0x0A对应10dBm)
 */
void drf1665_drv_cmd_set_tx_power(uint8_t tx_power)
{
    // 标记当前执行的指令为“设定发射功率”
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_SET_TX_POWER;

    // 构建指令帧(格式:FC 04 31 44 54 4B X1 XY)
    uint8_t cmd_buf[8] = {DRF1665_DRV_TX_HEADER, 0x04, DRF1665_DRV_CMD_SET_TX_POWER, 0};

    // 复制固定数据段(44 54 4B)
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 填充设定的信号强度值(X1)
    cmd_buf[6] = tx_power;

    // 计算校验和(使用drf1665_drv_crc8,校验前7字节)
    cmd_buf[7] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送指令(超时2000ms)
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清除指令标记
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析设定数据传输加速的回复
 * @param rx_buf 接收缓冲区(完整回复帧)
 * @param buf_len 缓冲区长度
 * @param actual_enable 输出参数:实际生效的加速状态(true=打开,false=关闭)
 * @return 0: 设定成功；-2: 禁止写入(非Coordinator节点)；-3: 写入失败；负数: 解析错误
 */
int drf1665_parse_set_data_accel_reply(uint8_t *rx_buf, uint16_t buf_len, bool *actual_enable)
{
    // 1. 校验包头与最小长度
    if (buf_len < 9 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1; // 包头错误或长度不足
    }

    // 2. 解析核心状态与实际参数
    uint8_t status = rx_buf[2];
    uint8_t param_x3 = rx_buf[4]; // X3 = 发送的X1(实际生效的参数)

    if (status == 0x0A) 
    {
        *actual_enable = (param_x3 == 0xA1);
        APP_DRF1665_LOG_I("数据传输加速%s成功(写入后需重启生效,全网将缩成星型网络)", 
              *actual_enable ? "打开" : "关闭");
        return 0;  // 参数正确,写入成功
    } 
    else if (status == 0x0B) 
    {
        APP_DRF1665_LOG_E("禁止写入数据传输加速(模块为Router/End Device,仅Coordinator支持)");
        return -2; // 禁止写入
    } 
    else if (status == 0x0C) 
    {
        APP_DRF1665_LOG_E("数据传输加速写入失败");
        return -3; // 写入失败
    } 
    else 
    {
        LOG_W("未知回复状态: 0x%02X", status);
        return -4; // 未知状态
    }

    // 3. 冗余校验指令码(确保是目标指令的回复)
    if (rx_buf[3] != DRF1665_DRV_CMD_TOGGLE_DATA_ACCEL) 
    {
        return -5; // 指令码不匹配
    }

    // 4. 校验固定数据段(44 54 4B)
    if (memcmp(&rx_buf[5], DRF1665_DRV_CMD_FIX_DATA, 3) != 0) 
    {
        return -6; // 固定数据不匹配
    }

    // 5. 校验和验证(使用drf1665_drv_crc8,校验前n-1字节)
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        return -7; // 校验和错误
    }
}

/**
 * @brief 设定模块打开/关闭数据传输加速
 * @param enable true: 打开加速(X1=0xA1)；false: 关闭加速(X1=0x00)
 */
void drf1665_drv_cmd_set_data_accel(bool enable)
{
    // 只对coordinator模块执行
    if (app_drf1665_run_param.node_type != DRF1665_NODE_TYPE_COORDINATOR) 
    {
        APP_DRF1665_LOG_E("当前节点不是协调器");
        return;
    }

    // 标记当前执行的指令
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_TOGGLE_DATA_ACCEL;

    // 构建指令帧(格式:FC 04 10 44 54 4B X1 XY)
    uint8_t cmd_buf[8] = {DRF1665_DRV_TX_HEADER, 0x04, DRF1665_DRV_CMD_TOGGLE_DATA_ACCEL, 0};

    // 复制固定数据段(44 54 4B)
    memcpy(&cmd_buf[3], DRF1665_DRV_CMD_FIX_DATA, 3);

    // 设置加速使能参数(X1)
    cmd_buf[6] = enable ? 0xA1 : 0x00;

    // 计算校验和(使用drf1665_drv_crc8,校验前7字节)
    cmd_buf[7] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送指令(超时2000ms)
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 2000);

    // 清除指令标记
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析DRF1665模块写参数命令的回复帧
 *
 * 该函数用于解析来自DRF1665模块针对写参数命令的应答数据,校验协议格式并判断执行结果。
 *
 * @param[in] rx_buf   指向接收缓冲区的指针,包含完整的回复帧数据
 * @param[in] buf_len  接收缓冲区的数据长度(单位:字节)
 *
 * @return int         解析结果状态码:
 *                     - 0: 写入成功(需重启生效)
 *                     - -1: 包头错误或数据长度不足7字节
 *                     - -2: 数据长度字段与实际不符
 *                     - -3: 指令码不匹配
 *                     - -4: 固定数据段校验失败
 *                     - -5: 校验和错误
 *                     - -6: 参数超出允许范围,写入失败
 *                     - -7: 当前处于非配置模式,禁止写入
 *                     - -8: 返回了未知的状态码
 */
int drf1665_parse_write_param_reply(uint8_t *rx_buf, uint16_t buf_len)
{
    // 1. 校验包头与最小长度(回复帧至少7字节)
    if (buf_len < 7 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1;
    }

    // 2. 解析数据长度和状态
    uint8_t data_len = rx_buf[1];
    uint8_t status = rx_buf[2];

    if (buf_len < data_len + 4) {
        return -2;  // 长度不足
    }

    // 3. 校验指令码
    if (rx_buf[3] != DRF1665_DRV_CMD_WRITE_MODULE_PARAM) 
    {
        return -3;
    }

    // 4. 校验固定数据段
    if (memcmp(&rx_buf[4], DRF1665_DRV_CMD_FIX_DATA, 3) != 0) 
    {
        return -4;
    }

    // 5. 校验和验证
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        return -5;
    }

    // 6. 解析结果
    if (status == 0x0A) 
    {
        APP_DRF1665_LOG_I("模块参数写入成功(需重启生效)");
        return 0;
    } 
    else if (status == 0x0C) 
    {
        APP_DRF1665_LOG_E("参数超范围,写入失败");
        return -6;
    } 
    else if (status == 0x0B) 
    {
        APP_DRF1665_LOG_E("禁止写入(非配置模式)");
        return -7;
    } 
    else 
    {
        LOG_W("未知状态: 0x%02X", status);
        return -8;
    }
}

/**
 * @brief 向DRF1665模块写入配置参数的驱动函数
 *
 * 该函数用于构造并向DRF1665无线模块发送写入参数的命令数据包。数据包中包含基础参数、
 * 从模块参数和当前模块参数等配置信息,并通过AT指令接口发送给模块。
 *
 * @note 本函数不接收参数,也不返回值。
 *       所有参数均从全局运行参数结构体 `app_drf1665_run_param` 中获取。
 *       发送完成后会清除当前命令标记。
 */
void drf1665_drv_cmd_write_param(void)
{
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_WRITE_MODULE_PARAM;

    // 总长度计算:1(包头) + 1(数据长度) + 1(指令码) + 基础参数(20) + 从模块参数(16) + 当前模块参数(7) + 1(校验和) = 47字节
    uint8_t write_param_buf[47] = {0};
    uint16_t buf_idx = 0;

    // 1. 包头、数据长度、指令码
    write_param_buf[buf_idx++] = DRF1665_DRV_TX_HEADER;  // 包头
    write_param_buf[buf_idx++] = 0x2B;  // 数据总长度:20+16+7=43字节(0x2B=43)
    write_param_buf[buf_idx++] = DRF1665_DRV_CMD_WRITE_MODULE_PARAM;  // 指令码

    // 2. 固定数据段(44 54 4B)
    memcpy(&write_param_buf[buf_idx], DRF1665_DRV_CMD_FIX_DATA, DRF1665_FIX_DATA_LEN);
    buf_idx += DRF1665_FIX_DATA_LEN;
    // 固定值A5
    write_param_buf[buf_idx++] = 0xA5;

    // 3. 基础参数(X4~X19,16字节)
    // X4: 节点类型(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.node_type;
    // X5~X6: PAN ID(2字节,大端)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.pan_id >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.pan_id & 0xFF;
    // X7: 频道(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.channel;
    // X8: 传输模式(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.transmit_mode;
    // X9~X10: 自定义地址(2字节,大端)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.custom_addr >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.custom_addr & 0xFF;
    // X11~X12: 保留值(2字节)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.reserved1 >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.reserved1 & 0xFF;
    // X13: 波特率(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.baud_rate;
    // X14: 数据位(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.data_bits;
    // X15: 停止位(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.stop_bits;
    // X16: 校验位(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.parity;
    // X17~X18: 保留值(2字节)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.reserved2 >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.reserved2 & 0xFF;
    // X19: 天线选择(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.antenna_sel;
    // 基础参数总字节:6+1+2+1+1+2+2+1+1+1+1+2+1=20

    // 4. 从模块参数(X28~X43,16字节)
    // X28: 从节点类型(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_node_type;
    // X29~X30: 从PAN ID(2字节)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.slave_pan_id >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_pan_id & 0xFF;
    // X31: 从频道(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_channel;
    // X32: 从传输模式(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_transmit_mode;
    // X33~X34: 从自定义地址(2字节)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.slave_custom_addr >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_custom_addr & 0xFF;
    // X35~X36: 从保留值(2字节)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.slave_reserved1 >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_reserved1 & 0xFF;
    // X37: 从波特率(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_baud_rate;
    // X38: 从数据位(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_data_bits;
    // X39: 从停止位(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_stop_bits;
    // X40: 从校验位(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_parity;
    // X41~X42: 从保留值(2字节)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.slave_reserved2 >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_reserved2 & 0xFF;
    // X43: 从天线选择(1字节)→ 总16字节
    write_param_buf[buf_idx++] = app_drf1665_run_param.slave_antenna_sel;

    // 5. 当前模块参数(X44~X50,7字节)
    // X44: 保留值(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.reserved3;
    // X45: 是否加密(1字节)
    write_param_buf[buf_idx++] = app_drf1665_run_param.is_encrypted;
    // X46~X49: 密码(4字节,大端)
    write_param_buf[buf_idx++] = (app_drf1665_run_param.password >> 24) & 0xFF;
    write_param_buf[buf_idx++] = (app_drf1665_run_param.password >> 16) & 0xFF;
    write_param_buf[buf_idx++] = (app_drf1665_run_param.password >> 8) & 0xFF;
    write_param_buf[buf_idx++] = app_drf1665_run_param.password & 0xFF;
    // X50: LoRa参数(1字节)→ 总7字节
    write_param_buf[buf_idx++] = app_drf1665_run_param.lora_param;

    // 6. 计算校验和(前47字节)
    write_param_buf[buf_idx] = drf1665_drv_crc8(write_param_buf, sizeof(write_param_buf) - 1);

    // 7. 调试打印
    LOG_HEX(write_param_buf, sizeof(write_param_buf));

    // 8. 发送指令(超时3000ms)
    drf1665_send_at_cmd(write_param_buf, sizeof(write_param_buf), 3000);

    // 9. 清除指令标记
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析远程写入模块参数的回复
 * @param rx_buf 接收缓冲区(完整回复帧)
 * @param buf_len 缓冲区长度
 * @param resp_short_addr 输出:回复中远程模块的短地址
 * @return 0: 写入成功；-2: 写入失败；-3: 禁止写入；负数: 解析错误
 */
int drf1665_parse_remote_write_reply(uint8_t *rx_buf, uint16_t buf_len, uint16_t *resp_short_addr)
{
    // 1. 校验包头与最小长度(回复帧至少7字节:FA + X1 + 0A + 08 + X2 + X3 + XY)
    if (buf_len < 7 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1;
    }

    // 2. 解析核心状态(0x0A成功,0x0B失败,0x0C禁止)
    uint8_t status = rx_buf[2];
    if (status == 0x0A) 
    {
        APP_DRF1665_LOG_I("远程模块参数写入成功");
    }
    else if (status == 0x0B) 
    {
        APP_DRF1665_LOG_E("远程模块参数写入失败(可能参数错误或模块无响应)");
        return -2;
    } 
    else if (status == 0x0C) 
    {
        APP_DRF1665_LOG_E("远程模块参数禁止写入(当前模块非Coordinator或权限不足)");
        return -3;
    } 
    else 
    {
        LOG_W("远程写入回复:未知状态码 0x%02X", status);
        return -4;
    }

    // 3. 校验指令码是否匹配
    if (rx_buf[3] != DRF1665_DRV_CMD_REMOTE_WRITE_PARAM) 
    {
        APP_DRF1665_LOG_E("远程写入回复:指令码不匹配(实际:0x%02X,预期:0x%02X)", 
              rx_buf[3], DRF1665_DRV_CMD_REMOTE_WRITE_PARAM);
        return -5;
    }

    // 4. 解析远程模块短地址(X2 X3,大端模式)
    if (buf_len < 5) 
    {  // 确保短地址字段(X2、X3)存在
        APP_DRF1665_LOG_E("远程写入回复:短地址字段不完整(长度不足)");
        return -6;
    }
    *resp_short_addr = (rx_buf[4] << 8) | rx_buf[5];
    APP_DRF1665_LOG_I("远程写入目标模块短地址:0x%04X", *resp_short_addr);

    // 5. 校验和验证(使用drf1665_drv_crc8,校验前n-1字节)
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        APP_DRF1665_LOG_E("远程写入回复:校验和错误(计算:0x%02X,接收:0x%02X)", calc_sum, checksum);
        return -7;
    }

    return 0; // 解析成功
}

/**
 * @brief 远程写入某个模块的参数(使用APP_DRF1665_REMOTE_PARAM_T结构体)
 * @param param 要写入的远程模块参数(包含短地址和各项配置)
 */
void drf1665_drv_cmd_remote_write_param(APP_DRF1665_REMOTE_PARAM_T *param)
{
    // 只对coordinator模块执行
    if (app_drf1665_run_param.node_type != DRF1665_NODE_TYPE_COORDINATOR) 
    {
        APP_DRF1665_LOG_E("当前节点不是协调器");
        return;
    }

    // 标记当前执行的指令
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_REMOTE_WRITE_PARAM;

    // 指令帧总长度:1(包头) + 1(长度X1) + 1(指令码) + 3(固定数据) + 2(短地址) + 12(参数) + 1(校验和) = 21字节
    uint8_t cmd_buf[21] = {DRF1665_DRV_TX_HEADER, 0x00, DRF1665_DRV_CMD_REMOTE_WRITE_PARAM, 0};
    uint16_t buf_idx = 3;  // 从固定数据段开始填充(跳过包头、长度、指令码)

    // 填充固定数据段(44 54 4B)
    memcpy(&cmd_buf[buf_idx], DRF1665_DRV_CMD_FIX_DATA, 3);
    buf_idx += 3;

    // 填充远程模块短地址(大端模式,X2 X3)
    cmd_buf[buf_idx++] = (param->remote_short_addr >> 8) & 0xFF;  // 短地址高字节
    cmd_buf[buf_idx++] = param->remote_short_addr & 0xFF;         // 短地址低字节

    // 按协议顺序填充参数(X4~X15)
    cmd_buf[buf_idx++] = param->node_type;                  // X4: 节点类型
    cmd_buf[buf_idx++] = (param->pan_id >> 8) & 0xFF;       // X5: PAN ID高字节
    cmd_buf[buf_idx++] = param->pan_id & 0xFF;              // X6: PAN ID低字节
    cmd_buf[buf_idx++] = param->channel;                    // X7: 频道
    cmd_buf[buf_idx++] = param->transmit_mode;              // X8: 传输模式
    cmd_buf[buf_idx++] = (param->custom_addr >> 8) & 0xFF;  // X9: 自定义地址高字节
    cmd_buf[buf_idx++] = param->custom_addr & 0xFF;         // X10: 自定义地址低字节
    cmd_buf[buf_idx++] = param->baud_rate;                  // X11: 波特率
    cmd_buf[buf_idx++] = param->data_bits;                  // X12: 数据位
    cmd_buf[buf_idx++] = param->stop_bits;                  // X13: 停止位
    cmd_buf[buf_idx++] = param->parity;                     // X14: 校验位
    cmd_buf[buf_idx++] = param->lora_param;                 // X15: LoRa集成参数

    // 设置数据长度字段(X1 = 固定数据(3) + 短地址(2) + 参数(12) = 17 → 0x11)
    cmd_buf[1] = 0x11;

    // 计算校验和(使用drf1665_drv_crc8,校验前20字节)
    cmd_buf[20] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送指令(超时2000ms)
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 5000);

    // 清除指令标记
    app_drf1665_run_param.cur_set_cmd = 0;
}

/**
 * @brief 解析远程重启模块的回复
 * @param rx_buf 接收缓冲区(完整回复帧)
 * @param buf_len 缓冲区长度
 * @param resp_short_addr 输出:回复中远程模块的短地址
 * @return 0: 重启成功；-2: 重启失败；负数: 解析错误
 */
int drf1665_parse_remote_reset_reply(uint8_t *rx_buf, uint16_t buf_len, uint16_t *resp_short_addr)
{
    // 1. 校验包头与最小长度(回复帧至少6字节:FA + X1 + 0A + 07 + X2 + X3 + XY)
    if (buf_len < 6 || rx_buf[0] != DRF1665_DRV_RX_HEADER) 
    {
        return -1;
    }

    // 2. 解析核心状态(0x0A成功,0x0B失败)
    uint8_t status = rx_buf[2];
    if (status == 0x0A) 
    {
        APP_DRF1665_LOG_I("远程模块重启成功");
    } 
    else if (status == 0x0B) 
    {
        APP_DRF1665_LOG_E("远程模块重启失败");
        return -2;
    } 
    else 
    {
        LOG_W("远程重启回复:未知状态码 0x%02X", status);
        return -3;
    }

    // 3. 校验指令码是否匹配
    if (rx_buf[3] != DRF1665_DRV_CMD_REMOTE_RESET_MODULE) 
    {
        APP_DRF1665_LOG_E("远程重启回复:指令码不匹配(实际:0x%02X,预期:0x%02X)", 
              rx_buf[3], DRF1665_DRV_CMD_REMOTE_RESET_MODULE);
        return -4;
    }

    // 4. 解析远程模块短地址(X2 X3,大端模式)
    if (buf_len < 5) 
    {  
        // 确保短地址字段(X2、X3)存在
        APP_DRF1665_LOG_E("远程重启回复:短地址字段不完整(长度不足)");
        return -5;
    }
    *resp_short_addr = (rx_buf[4] << 8) | rx_buf[5];
    APP_DRF1665_LOG_I("远程重启目标模块短地址:0x%04X", *resp_short_addr);

    // 5. 校验和验证(使用drf1665_drv_crc8,校验前n-1字节)
    uint8_t checksum = rx_buf[buf_len - 1];
    uint8_t calc_sum = drf1665_drv_crc8(rx_buf, buf_len - 1);
    if (calc_sum != checksum) 
    {
        APP_DRF1665_LOG_E("远程重启回复:校验和错误(计算:0x%02X,接收:0x%02X)", calc_sum, checksum);
        return -6;
    }

    return 0; // 解析成功且重启成功
}

/**
 * @brief 远程重启指定短地址的模块
 * @param remote_short_addr 远程模块的短地址(2字节)
 */
void drf1665_drv_cmd_remote_reset(uint16_t remote_short_addr)
{   
    // 只对coordinator模块执行
    if (app_drf1665_run_param.node_type != DRF1665_NODE_TYPE_COORDINATOR) 
    {
        APP_DRF1665_LOG_E("当前节点不是协调器");
        return;
    }

    // 标记当前执行的指令
    app_drf1665_run_param.cur_set_cmd = DRF1665_DRV_CMD_REMOTE_RESET_MODULE;

    // 构建指令帧(格式:FC(1) + 05(1) + 07(1) + 44 54 4B(3) + X1 X2(2) + XY(1) → 总9字节)
    uint8_t cmd_buf[9] = {DRF1665_DRV_TX_HEADER, 0x05, DRF1665_DRV_CMD_REMOTE_RESET_MODULE, 0};
    uint16_t buf_idx = 3;  // 从固定数据段开始填充

    // 填充固定数据段(44 54 4B,3字节)
    memcpy(&cmd_buf[buf_idx], DRF1665_DRV_CMD_FIX_DATA, 3);
    buf_idx += 3;

    // 填充远程模块短地址(X1=高字节,X2=低字节,2字节)
    cmd_buf[buf_idx++] = (remote_short_addr >> 8) & 0xFF;  // X1
    cmd_buf[buf_idx++] = remote_short_addr & 0xFF;         // X2

    // 计算校验和(使用drf1665_drv_crc8,校验前8字节)
    cmd_buf[8] = drf1665_drv_crc8(cmd_buf, sizeof(cmd_buf) - 1);

    // 调试打印指令帧(9字节)
    LOG_HEX(cmd_buf, sizeof(cmd_buf));

    // 发送指令(超时2000ms)
    drf1665_send_at_cmd(cmd_buf, sizeof(cmd_buf), 5000);

    // 清除指令标记
    app_drf1665_run_param.cur_set_cmd = 0;
}


/**
 * @brief 初始化DRF1665驱动相关的GPIO引脚
 * 
 * 该函数用于初始化DRF1665芯片驱动所需的所有GPIO引脚，
 * 包括电源控制引脚、按键控制引脚和复位控制引脚的配置。
 * 
 * @param 无
 * @return 无
 */
void drf1665_drv_gpio_init(void)
{
    // 配置电源控制引脚为输出模式
    io_cfg_output(DRF1665_DRV_POWER_PIN);

    // 默认关闭电源
    DRF1665_DRV_POWER_OFF();

    // 配置按键控制引脚为输入模式
    io_cfg_input(DRF1665_DRV_KEY_PIN);
    // 配置无上下拉
    io_pull_write(DRF1665_DRV_KEY_PIN,IO_PULL_DISABLE);

    // 配置复位控制引脚为输入模式，无上下拉
    io_cfg_input(DRF1665_DRV_RESET_PIN);
    io_pull_write(DRF1665_DRV_RESET_PIN,IO_PULL_DISABLE);
}

// TODO: 目前调试下来，存在问题，不好用，总是无法唤醒
/**
 * @brief 唤醒DRF1665驱动芯片
 * 
 * 该函数通过按键控制引脚来唤醒DRF1665芯片，具体操作包括：
 * 1. 配置引脚为输出模式并下拉电平
 * 2. 延时一段时间后恢复引脚为输入模式
 * 
 * @param 无
 * 
 * @return 无
 */
void drf1665_drv_wakeup(void)
{
    APP_DRF1665_LOG_I("Wake up drf1665 through the key.");

    // 延迟
    app_drf1665_delay(1000);

    // 配置按键控制引脚为输出模式
    io_cfg_output(DRF1665_DRV_KEY_PIN);

    // 下拉
    DRF1665_DRV_KEY_OFF();

    // 延迟
    app_drf1665_delay(4);

    // 配置按键控制引脚为输入模式，无上下拉
    io_cfg_input(DRF1665_DRV_KEY_PIN);
    io_pull_write(DRF1665_DRV_KEY_PIN,IO_PULL_UP);
}

// 发送测试数据
void drf1665_drv_cmd_send_test_data(void)
{
    // end device发送测试数据
    if (app_drf1665_run_param.node_type == DRF1665_NODE_TYPE_END_DEVICE) 
    {
        APP_DRF1665_LOG_I("end device 发送测试数据");
        uint8_t test_buf[6] = {1,2,3,4,5,6};

        drf1665_send_data(test_buf,sizeof(test_buf));
    }
}
