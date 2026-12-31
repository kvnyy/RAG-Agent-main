#ifndef __API_HF_LPT262_H__
#define __API_HF_LPT262_H__

#include <stdint.h>
#include <stdbool.h>

#define CUSTOM_SOFT_VERSION     "1.0.0"

/* ================= 宏开关 =================== */
#define HISTORY_LINE_DEBUG      1			// 历史消息，按行显示

/* ================= 数据接收缓冲 (MCU 只有 16KB SRAM) ================= */
#define HF_RX_RING_SIZE     	2048     	// 接收环形缓冲区 (一行OTADATA 约 1KB)
#define HF_RX_RING_MASK			(HF_RX_RING_SIZE - 1)
#define HF_TX_BUF_SIZE      	512     	// 发送缓冲区
#define HF_LINE_MAX_LEN     	1300     	// 单行解析最大长度 (包512时hex=1024+前缀约1050)

/* ================= 日志记录配置 ================= */
#define HF_HISTORY_LINE_LEN     64          // 每条日志记录长度64字节
#define HF_HISTORY_MAX_LINES    8           // 日志记录总数 (不允许动态扩展)

/* ================= 事件队列配置 ================= */
#define HF_EVENT_QUEUE_SIZE     12           // 事件队列大小 (不允许动态扩展)

/* ================= 模块固定配置 ================= */
#define HF_SN_LEN	            12
#define HF_BSSID_LEN			32
#define HF_SSID_LEN				32
#define HF_IP_LEN				15	
#define HF_AP_SCAN_TIMES		60000		//60秒发一次AP探测

/* ================= OTA 升级配置 ================= */
#define HF_OTA_PACKET_MAX_SIZE   (58 * 1024)
#define HF_OTA_CRC_SIZE      	 4

#if 1   // 0=128字节/包(默认)   1=512字节/包(更高效)
#define HF_OTA_PACKET_SIZE       512
#else
#define HF_OTA_PACKET_SIZE       128
#endif

#define HF_OTA_FLASH_PAGE_SIZE   512
#define HF_OTA_MAX_RETRY         5
#define HF_OTA_RETRY_TIMEOUT_MS  3000
#define HF_OTA_TOTAL_TIMEOUT_MS  300000
#define HF_FACTORY_TIMEOUT_MS    30000  // 厂测模式下，最大的超时时间

/* ================= 临界区保护宏 (针对 Cortex-M0+) ================= */
#define ENTER_CRITICAL() uint32_t _primask = __get_PRIMASK(); __disable_irq()
// 恢复之前的 PRIMASK 状态 (如果之前中断是开的，就开；如果是关的，保持关)
#define EXIT_CRITICAL()  __set_PRIMASK(_primask)

/* ================= 网络校时相关定义 ================= */
#define HF_NTP_TIMEOUT_MS      5000    // NTP请求超时时间
#define HF_NTP_SYNC_INTERVAL   1800000 // NTP同步间隔(30分钟)

typedef enum {
    HF_NTP_ERR_NONE = 0,     // 无错误
    HF_NTP_ERR_NOT_CONNECTED,// 未联网
    HF_NTP_ERR_TIMEOUT,      // 请求超时
    HF_NTP_ERR_PARSE,        // 时间解析错误
    HF_NTP_ERR_DISABLED,     // NTP功能未启用
} hf_ntp_err_e;

typedef struct {
    uint8_t year;      // 年份（后两位，如25表示2025）
    uint8_t month;     // 月份（1-12）
    uint8_t day;       // 日期（1-31）
    uint8_t hour;      // 小时（0-23）
    uint8_t minute;    // 分钟（0-59）
    uint8_t second;    // 秒（0-59）
} hf_ntp_time_t;

typedef void (*hf_ntp_sync_cb_t)(hf_ntp_err_e err, const hf_ntp_time_t *time);

/* ================= 状态定义 ================= */
typedef enum {
    HF_STATE_IDLE = 0,      // 空闲，可发送新命令
    HF_STATE_WAIT_RESP,     // 已发送命令，等待 +ok 或 +ERR
	HF_STATE_WAIT_DATA,		// 新增一个，用于等待OTADATA数据包 
} hf_at_state_t;

typedef enum {
	HF_INIT_Z=0,			// 开机先复位
	HF_INIT_WAIT,           // 如果打开了MCUOTA的功能，上电后WIFI会主动上报来获取, 大概给500ms的时间去等待
	HF_INIT_OTAON,			// 打开MCUOTA的使能
    HF_INIT_NTP_CHECK,		// 查询NTP功能当前的启用状态
    HF_INIT_NTP_EN,         // 打开NTP功能
	HF_INIT_SCAN,			// 扫描阶段， 一直循环扫描是否存在AT设备
	HF_INIT_CONFIG,			// 默认开机进行初始化模组
	HF_INIT_SID,			// 写入物模型
	HF_INIT_MODE,			// 启用SoftAP配网
	HF_INIT_REBOOT,			// 重启
	HF_INIT_RESET,			// 重置
	HF_INIT_DESID,          // 清空所有的配置信息
	HF_INIT_END,			// 结束，等待模块重启
    HF_INIT_WSSID,          // 设置WIFI SSID
    HF_INIT_WSKEY,          // 设置WIFI密码
    HF_INIT_FACTORY,        // 工厂模式
    HF_INIT_FACTORY_WAIT,   // 工厂模式完成等待
    HF_INIT_FACTORY_DONE,   // 工厂模式完成
	HF_INIT_MAX
} hf_at_init_e;

typedef enum {
    HF_EVENT_NONE = 0,          // 无事件
    HF_EVENT_REBOOT,            // 重启模组 AT+Z
    HF_EVENT_RESET,             // 解绑重置配网 AT+RESET
    HF_EVENT_FACTORY,           // 工厂模式 AT+FACTORY
    HF_EVENT_GET_STATE,         // 查询状态 
    HF_EVENT_NTP_SYNC,          // NTP同步事件
    HF_EVENT_REPORT_WATER,      // 上报水质数据
    HF_EVENT_REPORT_FILTER_1,   // 上报滤芯1数据
	HF_EVENT_REPORT_FILTER_2,   // 上报滤芯2数据
    HF_EVENT_REPORT_FAULT,      // 上报故障数据
    HF_EVENT_REPORT_SPEED,      // 上报流速数据
    HF_EVENT_REPORT_GAPTIME,    // 上报再生间隔时间
    HF_EVENT_REPORT_OTA,        // 上报OTA状态
    HF_EVENT_MAX
} hf_event_type_e;

typedef enum {
    HF_OTA_ACTION_CHECK = 0,    // 检查新版本
    HF_OTA_ACTION_START = 1,    // 启动升级
} hf_ota_action_e;

typedef enum {
    HF_OTA_STATE_IDLE = 0,      // 空闲
    HF_OTA_STATE_START,         // 收到AT+OTASTART
    HF_OTA_STATE_GET_DATA,      // 获取OTA数据
    HF_OTA_STATE_END,           // 收到AT+OTAEND
    HF_OTA_STATE_VERIFY,        // 校验数据
    HF_OTA_STATE_FLASH,         // 烧录Flash
    HF_OTA_STATE_REBOOT,        // 重启
} hf_ota_state_e;

typedef enum {
    HF_OTA_ERR_NONE = 0,        // 无错误
    HF_OTA_ERR_TIMEOUT,         // 总超时
    HF_OTA_ERR_MAX_RETRY,       // 重发次数超限
    HF_OTA_ERR_CRC,             // CRC校验失败
    HF_OTA_ERR_SIZE,            // 固件大小超限
} hf_ota_err_e;

typedef enum {
    HF_CMD_RESULT_NONE = 0,     // 无结果
    HF_CMD_RESULT_OK,           // 执行成功 (+ok)
    HF_CMD_RESULT_ERR,          // 执行失败 (+ERR)
    HF_CMD_RESULT_TIMEOUT,      // 超时未响应
} hf_cmd_result_e;

typedef enum {
    HF_CMD_ERR_NONE = 0,     // 无错误
    HF_CMD_ERR_FORMAT,       // 格式错误
    HF_CMD_ERR_INVALID,      // 无效命令
    HF_CMD_ERR_SYMBOL,       // 无效符号
    HF_CMD_ERR_PARAM,        // 无效参数
    HF_CMD_ERR_UNUSED,       // 不允许
} hf_cmd_err_e;

typedef enum {
    HF_WIFI_DISCONNECT = 0,
    HF_WIFI_CONNECTTING,
    HF_WIFI_CONNECT,
    HF_SERVER_CONNECT,      	// 连云成功
} hf_wifi_status_t;

typedef enum {
	HF_RSSI_20 = 0,				// 0格信号
	HF_RSSI_40,					// 1格信号
	HF_RSSI_60,					// 2格信号
	HF_RSSI_80,					// 3格信号
	HF_RSSI_100					// 4格信号
} hf_rssi_e;

/* ================= 业务回调定义 ================= */
typedef bool (*hf_app_ctrl_cb_t)(const char *service, const char *json_data);

typedef enum {
    HF_PUTCHAR_ERR_OK          = 0,
    HF_PUTCHAR_ERR_UNKNOWN     = 1,
    HF_PUTCHAR_ERR_JSON        = 2,
    HF_PUTCHAR_ERR_BUSY        = 3,
} hf_putchar_err_e;
typedef void (*hf_cmd_result_cb_t)(hf_cmd_result_e result, const char *cmd);

typedef struct {
    uint32_t purify_water;
    uint32_t waste_water;
    uint32_t total_water;
} hf_water_data_t;

typedef struct {
    uint8_t id;
    uint8_t rst_flag;
    uint8_t filter_type;
    uint8_t alarm;
    uint8_t left_per;
    uint32_t left_time;
} hf_filter_data_t;

typedef bool (*hf_report_water_cb_t)(hf_water_data_t *data);
typedef bool (*hf_report_filter_cb_t)(hf_filter_data_t *data);
typedef bool (*hf_report_fault_cb_t)(uint8_t *code);
typedef bool (*hf_report_water_speed_cb_t)(uint32_t *speed);

typedef void (*hf_event_done_cb_t)(hf_cmd_result_e result, void *arg);

typedef struct {
    hf_ota_action_e action;             // 升级动作
    char version[64];                   // 当前版本号
    char introduction[128];             // 版本描述
    uint32_t boot_time;                 // 升级完成时间（秒）
    uint8_t progress;                   // 升级进度（0-100）
} hf_ota_data_t;

typedef bool (*hf_report_ota_cb_t)(hf_ota_data_t *data);

typedef bool (*hf_ota_flash_write_cb_t)(uint32_t offset, const uint8_t *data, uint32_t len);
typedef bool (*hf_ota_flash_erase_cb_t)(uint32_t offset, uint32_t len);

typedef struct {
    hf_ota_state_e state;               // OTA状态
    uint32_t total_size;                // 固件总大小（从AT+OTASTART获取，包含CRC）
    uint32_t firmware_size;             // 固件实际大小（不含CRC）
    uint32_t received_size;             // 已接收大小（不包含CRC）
    uint32_t flash_offset;              // Flash写入偏移量（不含CRC）
    uint32_t expected_crc32;            // 预期CRC32（从固件末尾4字节提取）
	uint8_t crc32_buf[HF_OTA_CRC_SIZE];	// 预期CRC32（buffer)
	uint8_t crc32_offset;				// CRC32偏移
    uint16_t current_packet;            // 当前包号
	uint16_t total_packet;
    uint8_t page_buf[HF_OTA_FLASH_PAGE_SIZE] __attribute__((aligned(4))); // Flash页缓冲区（全局，避免栈溢出）
    //uint8_t bin_buf[HF_OTA_PACKET_SIZE] __attribute__((aligned(4)));     // 当前包hex解码缓冲区（全局，避免栈溢出）
    uint16_t page_pos;                  // 当前页缓冲区写入位置
    hf_ota_flash_write_cb_t flash_write_cb; // Flash写入回调
    hf_ota_flash_erase_cb_t flash_erase_cb; // Flash擦除回调
    
    uint8_t retry_count;                // 当前包重发次数
    uint32_t last_send_time;            // 上次发送请求的时间戳
    uint32_t start_time;                // OTA开始时间（用于总超时判断）
} hf_ota_ctx_t;

/**
 * @brief 硬件抽象层事件结构体
 *
 * 该结构体用于封装 WiFi 模块上报的各种事件（水位、滤芯、故障、水流速度等），
 * 以及对应的回调函数和用户参数。统一的事件队列元素类型。
 */
typedef struct {
    hf_event_type_e type;								///< 事件类型（水位上报、滤芯上报、故障上报、水流速度上报等）
    union {
        hf_report_water_cb_t water_cb;       			///< 水位上报回调
        hf_report_filter_cb_t filter_cb;     			///< 滤芯上报回调
        hf_report_fault_cb_t fault_cb;       			///< 故障上报回调
        hf_report_water_speed_cb_t water_speed_cb; 		///< 水流速度上报回调
        hf_report_ota_cb_t ota_cb;           			///< OTA状态上报回调
    } data_cb;                           				///< 不同事件类型对应的数据回调函数
    hf_event_done_cb_t done_cb;          				///< 事件处理完成后的通用回调（可选）
    void *arg;                           				///< 用户自定义参数，透传给上述回调函数
} hf_event_t;

typedef struct {
	char sn[HF_SN_LEN];			// 模块的sn
	hf_rssi_e e_rssi;			// 枚举类型的信号
	int8_t i_rssi;				// 数字类型的信号
//	char bssid[HF_BSSID_LEN];	// 下面三个属性，似乎无法读取
//	char ssid[HF_SSID_LEN];
//	char ip[HF_IP_LEN];	
} hf_module_attr_t;

/* ================= 数据上报回调（供应用层注册，vtable 模式） ================= */
typedef bool (*hf_report_water_get_cb_t)(hf_water_data_t *data);
typedef bool (*hf_report_filter_get_cb_t)(hf_filter_data_t *data);
typedef bool (*hf_report_fault_get_cb_t)(uint8_t *code);
typedef bool (*hf_report_water_speed_get_cb_t)(uint32_t *speed);
typedef bool (*hf_report_ota_get_cb_t)(hf_ota_data_t *data);
typedef bool (*hf_report_gaptime_get_cb_t)(uint32_t *gap_time);

typedef struct {

	/**
	  * brief true:	联网成功 false: 联网失败
	**/
	void (*on_wifi_is_connect)(bool is_connected);

	void (*on_ota_end)(uint32_t total_size, uint32_t crc32);
	void (*on_ota_progress)(uint8_t progress);
	void (*on_ota_fail)(hf_ota_err_e err);
	void (*on_ntp_time)(uint8_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);
    void (*on_factory_done)(uint8_t result);

	/* 数据上报回调（应用层通过全局变量或传感器填充 data） */
	hf_report_water_get_cb_t       report_water_get;
	hf_report_filter_get_cb_t      report_filter_get;
	hf_report_fault_get_cb_t       report_fault_get;
	hf_report_water_speed_get_cb_t report_water_speed_get;
	hf_report_ota_get_cb_t         report_ota_get;
	hf_report_gaptime_get_cb_t     report_gaptime_get;

} hf_vtable_t;

/* ================= 命令 Pending 队列 ================= */
#define HF_PENDING_CMD_MAX_LEN   256
#define HF_PENDING_QUEUE_SIZE    3

typedef struct {
    bool                active;
    char                cmd[HF_PENDING_CMD_MAX_LEN];
    uint16_t            cmd_len;
    uint32_t            timeout_ms;
    hf_event_done_cb_t  done_cb;
    void               *done_arg;
    uint32_t            enqueue_tick;
} hf_pending_slot_t;

typedef struct {
    hf_pending_slot_t slots[HF_PENDING_QUEUE_SIZE];
    uint16_t          count;
} hf_pending_queue_t;

/* ================= 核心上下文结构体 (替代原 g_wifi_com_info) ================= */
typedef struct {
    // 1. 串口接收 (RX)
    uint8_t rx_ring[HF_RX_RING_SIZE];
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    char line_buf[HF_LINE_MAX_LEN];
    uint16_t line_pos;
    
    // 2. 串口发送 (TX) - 适配中断发送
    uint8_t tx_buf[HF_TX_BUF_SIZE];
    uint16_t tx_len;
    uint16_t tx_index;
    bool tx_busy;           // 发送忙标志

    // 2. AT 命令状态机
    hf_at_state_t at_state;
	uint8_t scan_times;					      // 扫描计数器
    uint32_t cmd_start_tick;    
    uint32_t cmd_timeout_ms;   
	uint32_t wait_timeout_ms;   
    uint32_t last_wslq_tick;                  // 上次发送WSLQ命令的时间戳
    uint32_t last_state_tick;                 // 上次查询state的时间戳
    uint32_t delay_report_inc_ms;             // 延迟上报时间增量，用于控制上报频率
	uint32_t ntp_last_sync_tick;              // 上次同步时间戳
    char current_cmd[HF_HISTORY_LINE_LEN];    // 当前正在执行的命令
    hf_cmd_result_e cmd_result;               // 最近一次AT命令的执行结果
    hf_cmd_err_e cmd_err;                     // 最近一次AT命令的错误码
    uint8_t cmd_retry_count;                  // 当前命令重发计数
    hf_event_done_cb_t cmd_done_cb;           // 当前命令完成后的回调
    void *cmd_done_arg;                       // 回调参数
    void *cmd_resp_arg;                       // 来自模块的应答参数
    
    // 4. 业务状态
    hf_wifi_status_t wifi_status;
    hf_at_init_e proc_step;       // 初始化配置步骤
    hf_at_init_e next_step;       // 下一个配置步骤
    
#if HISTORY_LINE_DEBUG == 1
	// 5. 历史记录
    char history[HF_HISTORY_MAX_LINES][HF_HISTORY_LINE_LEN];
    uint16_t history_count;
    uint16_t history_index;
#endif
	
    // 6. 事件队列
    hf_event_t event_queue[HF_EVENT_QUEUE_SIZE];
    uint16_t event_head;
    uint16_t event_tail;
	
    // 7. 外部依赖注入
    uint32_t (*get_tick_ms)(void);
    
    // 8. 数据回调 (用于上报时获取数据)
    // hf_report_water_cb_t report_water_cb;
    // hf_report_filter_cb_t report_filter_cb;
    // hf_report_fault_cb_t report_fault_cb;
	// hf_report_water_speed_cb_t report_water_speed_cb;
	// hf_report_ota_cb_t report_ota_cb;
	
	// 9. 模块数据
	hf_module_attr_t module_attr;
	
	// 10. OTA 上下文
	hf_ota_ctx_t ota;
	
	// 11. 与外部的函数对接
	hf_vtable_t *base;

} wifi_ctx_t;

/* ================= API 接口 ================= */
void hf_protocol_stack_init(wifi_ctx_t *ctx, uint32_t (*get_tick)(void), hf_vtable_t *base);
void hf_protocol_rx_irq(wifi_ctx_t *ctx, uint8_t byte);
void hf_protocol_tx_irq(wifi_ctx_t *ctx); // 需在串口TX中断中调用
void hf_protocol_stack_entry(wifi_ctx_t *ctx, hf_app_ctrl_cb_t ctrl_cb);

// 历史记录接口 -- 调试使用
uint16_t HF_History_GetCount(wifi_ctx_t *ctx);
const char *HF_History_GetLine(wifi_ctx_t *ctx, uint16_t index);
void HF_History_Clear(wifi_ctx_t *ctx);

// 事件队列接口
bool hf_evt_push(wifi_ctx_t *ctx, const hf_event_t *event);
uint16_t HF_Event_GetCount(wifi_ctx_t *ctx);
void HF_Event_Clear(wifi_ctx_t *ctx);

// 命令结果查询接口
hf_cmd_result_e HF_Cmd_GetResult(wifi_ctx_t *ctx);
const char *HF_Cmd_GetCurrent(wifi_ctx_t *ctx);

// 数据回调注册接口
void HF_Register_ReportWaterCB(wifi_ctx_t *ctx, hf_report_water_cb_t cb);
void HF_Register_ReportFilterCB(wifi_ctx_t *ctx, hf_report_filter_cb_t cb);
void HF_Register_ReportFaultCB(wifi_ctx_t *ctx, hf_report_fault_cb_t cb);
void HF_Register_ReportWaterSpeed(wifi_ctx_t *ctx, hf_report_water_speed_cb_t cb);
void HF_Register_ReportOTA(wifi_ctx_t *ctx, hf_report_ota_cb_t cb);

// OTA接口
void hf_ota_register_flash_cb(wifi_ctx_t *ctx);

bool HF_OTA_Start(wifi_ctx_t *ctx);
void HF_OTA_Finish(wifi_ctx_t *ctx, bool success);
uint32_t HF_OTA_GetReceivedSize(wifi_ctx_t *ctx);
uint32_t HF_OTA_GetTotalSize(wifi_ctx_t *ctx);
uint32_t HF_OTA_GetMaxSize(void);
bool hf_ota_save_flag(uint32_t bin_len, uint32_t crc32);
uint32_t hf_ota_calc_crc32_flash(uint32_t start_addr, uint32_t len);

#endif
