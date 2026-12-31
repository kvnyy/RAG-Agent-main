/*************************************************
Copyright: chipsun 2021
File name: wifi_app.c
Author: 
Version: V00
Description:wifi应用模块

Others:
Log:20200611 初版
*************************************************/
/*include---------------------------------------*/
#include "app_wifi_app.h"
#include "api_canane_wifi_protocol.h"
#include "app_key_deal.h"
#include "app_work_statues.h"
#include "app_error_deal.h"
#include "app_filter_deal.h"
#include "api_iap_common.h"
#include "api_pwmbuzz_drv.h"

#include "app_tds_cal.h"
#include "api_hf_lpt262.h"

/*define---------------------------------------*/
/*15MS时机*/
#define UARTSCAN_WIFI_TIMEBASE_MS  (15)        
#define DEVDATA_SENDTIME      	(10000/UARTSCAN_WIFI_TIMEBASE_MS)

/*1分钟时基*/
//#define C_WIFIRESTART_TIME   180   //wifi模组的重启时间3小时

//static xdata TimeDly_t s_UartScan_WIFI_TimeDly;     //wifi串口扫描时基
/*globle variable------------------------------*/
WIFIAPP_Flag_T g_WIFIAPP_f = {0x00};      //WIFIapp使用的标志位
//xdata uint8_t g_Wifitimebase_1s = 0; //1计时时基
//xdata uint16_t g_WifiCfg_delay = 0; //配网延时5S计时

uint8_t g_Mcuotaup_step = C_OTAUPCODE_NONE;  //升级步骤
/*globle bit------------------------------------*/

/*Private function-----------------------------*/
//static xdata uint16_t s_DevData_Send_Time;     //设备发送时间 
// static uint8_t s_State_Work_wifi = 0;		     // RO机工作状态
static uint8_t s_Error_flag_wifi = 0x00;         // wifi错误标志位
static uint8_t s_State_wf_infactorymode = 0;	 // wifi模块厂测模式
static uint8_t s_State_wf_infactorymode_cnt = 0;	 // wifi模块厂测模式计数器
// static uint8_t s_Filter1_rst_flag = 0;		 // 滤芯1复位标志位
// static uint8_t s_Filter2_rst_flag = 0;		 // 滤芯2复位标志位

// 迁移的变量, 基本使用原文件的名称
// static uint16_t s_wf_lose_time_cnt = 0;      // 断网计时器
// static uint16_t s_wifi_cnnfail_t = 0;        // 联网失败计时器
// static uint8_t s_wfsend_1scnt = 0;           // 1秒时基计数器

//static uint8_t s_WifiApp_timebase = 0;   //WIFIAPP调用的时基
//static xdata CS_TwoByte_Type Int_WifiAppBuff1 = {0x0000};//中间计算变量
//static xdata uint8_t s_WifiRestar_cnt = 0; //wifi模组重启时间计时
/*function-------------------------------------*/

typedef enum {
	WF_ERR_NONE = 0x00,
	WF_ERR_WATERLEAKAGE = 0x01, //漏水
	WF_ERR_OUT_TIMEOUT = 0x02,	//出水超时
	WF_ERR_3IN1_FILTER = 0x03,	//3IN1滤芯时间到期
	WF_ERR_RO_FILTER = 0x04,	//RO滤芯时间到期
	WF_ERR_NO_WATER = 0X05,		//缺水
} wifi_errcode_e;

// 1. 定义唯一的上下文实例 (彻底替代原 g_wifi_com_info)
wifi_ctx_t g_wifi_ctx;

// 2. 处理华为 APP 下发的控制指令 (+PUTCHAR 回调)
// [16:15:47.000]收←◆+PUTCHAR=cleanTime,{"day":649561}
// [16:15:48.049]收←◆+PUTCHAR=mode,{"mode":1}
// [16:15:49.016]收←◆+PUTCHAR=mode,{"mode":3}

typedef bool (*app_ctrl_handler_t)(const char *json_data);
static void hf_evt_notify(hf_event_type_e event_type);

/// @brief WiFi断网检测任务 (每1秒调用一次)
/// @note 从api_canane_wifi_protocol.c迁移
#if 0
static void wifi_lost_detect_task(void)
{
    s_wfsend_1scnt++;
    if (s_wfsend_1scnt >= WIFI_1SBASE_TIME)  
    {
        s_wfsend_1scnt = 0;
        
        // 5分钟断网判断
        s_wf_lose_time_cnt++;
        if (s_wf_lose_time_cnt >= WIFI_LOST_TIME)  // 5分钟
        {
            s_wf_lose_time_cnt = WIFI_LOST_TIME;
            g_allother_usr_flag.bits.g_f_wifi_lostline = 1;  // 断网标记
            g_wifi_usr_falg.bits.b_wfcnn_ok = 0;
        }
        
        // 5分钟联网失败判断
        if (g_wifi_usr_falg.bits.b_wfcnn_ok)
        {
            s_wifi_cnnfail_t = 0;
        }
        else
        {
            s_wifi_cnnfail_t++;
            if (s_wifi_cnnfail_t >= WIFI_CNNFAIL_TIME)  // 5分钟
            {
                s_wifi_cnnfail_t = WIFI_CNNFAIL_TIME;
                g_allother_usr_flag.bits.g_f_wifinocnn_work = 1;
            }
        }
    }
}
#endif

static bool app_ctrl_clean_time(const char *json_data) {
    const char *p = strstr(json_data, "\"day\":");
    if (!p) return false;
    uint32_t day_val = atoi(p + 6);
    // TODO: 保留，服务器目前没有此类的操作
    return true;
}

/// @brief 处理滤芯复位指令
/// @param json_data 指令字符串
/// @param rst_flag 复位标志位
/// @return true
static bool app_ctrl_filter_reset(const char *json_data, uint8_t rst_flag) {
    if (strstr(json_data, "\"reset\":1")) {
        g_RstFilter_cmd |= rst_flag;
        BuzzConfig_fun(1, 1, 2);
		//hf_evt_notify(rst_flag == C_RST_CF_FILTER ? HF_EVENT_REPORT_FILTER_1 : HF_EVENT_REPORT_FILTER_2);
        return true;
    }
    return false;
}

static bool app_ctrl_filter_element1(const char *json_data) {
    return app_ctrl_filter_reset(json_data, C_RST_CF_FILTER);
}

static bool app_ctrl_filter_element2(const char *json_data) {
    return app_ctrl_filter_reset(json_data, C_RST_RO_FILTER);
}

static bool app_ctrl_rewater_gap_time(const char *json_data) {
    return app_ctrl_clean_time(json_data);
}

typedef struct {
    const char            *service;
    app_ctrl_handler_t     handler;
} app_ctrl_entry_t;

static const app_ctrl_entry_t s_app_ctrl_table[] = {
    {"cleanTime",       app_ctrl_clean_time},
    {"filterElement1",  app_ctrl_filter_element1},
    {"filterElement2",  app_ctrl_filter_element2},
    {"rewaterGapTime",  app_ctrl_rewater_gap_time},
};

static bool On_App_Control(const char *service, const char *json_data) {
    if (!service || !json_data) return false;

    for (uint16_t i = 0; i < sizeof(s_app_ctrl_table) / sizeof(s_app_ctrl_table[0]); i++) {
        if (s_app_ctrl_table[i].handler && strcmp(service, s_app_ctrl_table[i].service) == 0) {
            return s_app_ctrl_table[i].handler(json_data);
        }
    }
    return false;
}

static void on_wifi_is_connect(bool is_connected) {
	g_wifi_usr_falg.bits.b_wfcnn_ok = is_connected ? 1 : 0;
	g_wifi_usr_falg.bits.b_2G_info_getok = is_connected ? 1 : 0;

	if (is_connected)
	{
		/*清断网计时时间*/
		//s_wf_lose_time_cnt = 0;
		g_allother_usr_flag.bits.g_f_wifi_lostline = 0;
	}
}

/// @brief 获取滤芯数据
/// @param data 滤芯数据
/// @return true
static bool hf_report_filter_get_cb(hf_filter_data_t *data) 
{
	if (data == NULL) { return false; }

	// 按客户说明的删除一些不需要的内容
	if (data->id == 1) 
	{ 
		// 复合滤芯（3IN1)
		//data->rst_flag = s_Filter1_rst_flag;
		data->filter_type = 1;
		data->left_per =  g_F1_Percent;
		data->alarm = g_F1.state == C_FilterState_0 ? 0 : 1;
	}
	else 
	{ 
		// 反渗透膜滤芯, RO滤芯
		//data->rst_flag = s_Filter2_rst_flag;
		data->filter_type = 2;
		data->left_per = g_F2_Percent;
		data->alarm = g_F2.state == C_FilterState_0 ? 0 : 1; 
		//data->left_time = 1000;
	}
	
	return true;
}

/// @brief 获取净水出水数据
/// @param data 水数据
/// @return true
static bool hf_report_water_get_cb(hf_water_data_t *data) {
	if (data == NULL) { return false; }
	data->purify_water = TDSOUT_Param.TDS_Value;	// 净水（出水）
	data->waste_water = TDSIN_Param.TDS_Value;		// 原水（入水）
	uint32_t d_worddata_temp = 0;

	// 直接使用原来的公式
	d_worddata_temp = g_F2_AllFlow_L;	// 总的流量值
	d_worddata_temp *= g_F2_1000ML_MOD; // 由于纯水流量都是按1min存储一次的，为了同步，1.0L/min相当于1.0倍，再放大10倍
	d_worddata_temp /= 10;
	if (d_worddata_temp >= C_FILTER_ALLMAX_FLOW)
	{
		d_worddata_temp = C_FILTER_ALLMAX_FLOW;
	}
	data->total_water = d_worddata_temp;	// 节约塑料瓶

	return true;
}

/// @brief 获取故障码
/// @param code 故障码
/// @return true
static bool hf_report_fault_get_cb(uint8_t *code) {
	if (code == NULL) { 
		return false;
	}

	// 按优先级上报故障码, 漏水 > 超时 > 缺水, 只会覆盖上一个故障码, 不会累计多个故障码
	if (g_Error_Flag & cf_Error3)
	{//漏水
		*code = WF_ERR_WATERLEAKAGE;
	}
	else if (g_Error_Flag & cf_Error1)
	{//超时
		*code = WF_ERR_OUT_TIMEOUT;
	}
	else if (g_Error_Flag & cf_Error8)
	{//缺水
		*code = WF_ERR_NO_WATER;
	}
	
	return true;
}

/// @brief 日累计用水量
/// @param speed 日累计用水量
/// @return true
static bool hf_report_water_speed_get_cb(uint32_t *speed) {
	if (speed == NULL) { return false; }
	// 使用旧的公式
	uint32_t d_worddata_temp = 0;
	d_worddata_temp = g_watervoldaily_L;
	d_worddata_temp *= g_FILTERRAW_MOD;
	d_worddata_temp /= 10;
	uint16_t d_hworddata_temp = (uint16_t)d_worddata_temp;
	if (d_hworddata_temp >= C_FILTER_DAILY_LIMIT)
	{
		d_hworddata_temp = C_FILTER_DAILY_LIMIT;
	}
	*speed = d_hworddata_temp;  // 日累计用水量
	return true;
}

/// @brief 获取OTA数据
/// @param data OTA数据
/// @return true
static bool hf_report_ota_get_cb(hf_ota_data_t *data) {
	if (data == NULL) { return false; }

	return true;
}

/// @brief 获取再生间隔时间
/// @param gap_time 再生间隔时间
/// @return true
static bool hf_report_gaptime_get_cb(uint32_t *gap_time) {
	if (gap_time == NULL) { return false; }
	*gap_time = (uint32_t)TDSOUT_Param.Temperature;
	return true;
}

/**
 * @brief NTP时间同步完成回调
 * 
 * 将获取到的网络时间更新到全局时间结构体 g_wf_nettime_info
 * 
 * @param err   错误码
 * @param time  获取到的网络时间
 */
static void on_ntp_sync_done(uint8_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second) 
{
	// 更新全局时间结构体（与 api_canane_wifi_protocol.c 中的定义兼容）
	g_wf_nettime_info.net_time_info.year = year;
	g_wf_nettime_info.net_time_info.month = month;
	g_wf_nettime_info.net_time_info.day = day;
	g_wf_nettime_info.net_time_info.hour = hour;
	g_wf_nettime_info.net_time_info.minute = minute;
	g_wf_nettime_info.net_time_info.second = second;
	
	// 设置网络时间获取成功标志
	g_wifi_usr_falg.bits.b_wfgetnettime_ok = 1;
}

static void on_factory_done(uint8_t result) {
	if (result == 0)
	{
		// 工厂模式结束, 不会再次进入
		g_wifi_usr_extfalg.bits.b_wf_infactorymode = 0;
	}
	else
	{
		// 工厂模式失败, 清空，走正常流程
		s_State_wf_infactorymode = 0 ;
		g_wifi_usr_extfalg.bits.b_wf_infactorymode = 0;
	}
}

/// @brief 通知事件
/// @param event_type 事件类型
static void hf_evt_notify(hf_event_type_e event_type)
{	
	 hf_event_t event = {
		.type = event_type,
		.data_cb = NULL, 
		.done_cb = NULL,
		.arg = NULL,
	};

	switch (event_type)
	{
	default:
		break;
	}
	hf_evt_push(&g_wifi_ctx, &event);
}

// 3. 初始化
void Uart_WIFI_Init(void) {
	
	// 初始化协议栈
    static hf_vtable_t vtable_base = { 
		.on_wifi_is_connect = on_wifi_is_connect,
		.on_ntp_time = on_ntp_sync_done,
		.on_factory_done = on_factory_done,
		.report_water_get = hf_report_water_get_cb,
		.report_filter_get = hf_report_filter_get_cb,
		.report_fault_get = hf_report_fault_get_cb,
		.report_water_speed_get = hf_report_water_speed_get_cb,
		.report_ota_get = hf_report_ota_get_cb,
		.report_gaptime_get = hf_report_gaptime_get_cb,
	};
    hf_protocol_stack_init(&g_wifi_ctx, HAL_GetTick, &vtable_base);
	
	// 注册flash的api
	hf_ota_register_flash_cb(&g_wifi_ctx);
}

// 4. 主循环任务 (在 main 的 while(1) 中每 10ms 调用)
void Uart_WIFI_Mainloop(void) 
{
	// 5分钟固定上报数据
    if (g_wifi_usr_falg.bits.b_wfcnn_ok) // WiFi是否连接
	{	
		/* 故障状态改变 */
		if (s_Error_flag_wifi != g_Error_Flag)
		{
			s_Error_flag_wifi = g_Error_Flag;
			// 上报故障
			hf_evt_notify(HF_EVENT_REPORT_FAULT);
		}
							
		/* 滤芯1复位状态 手动 */
		if (g_WIFIAPP_f.bits.b_WifiF1RST_U)
		{
			g_WIFIAPP_f.bits.b_WifiF1RST_U = 0;
			hf_evt_notify(HF_EVENT_REPORT_FILTER_1);
		}
		/* 滤芯2复位状态 手动 */
		if (g_WIFIAPP_f.bits.b_WifiF2RST_U)
		{
			g_WIFIAPP_f.bits.b_WifiF2RST_U = 0; 
			hf_evt_notify(HF_EVENT_REPORT_FILTER_2);
		}     			
	}

	// wifi模块厂测模式改变
	if (s_State_wf_infactorymode == 0 && g_wifi_usr_extfalg.bits.b_wf_infactorymode == 1)
	{
		s_State_wf_infactorymode_cnt++;
		if (s_State_wf_infactorymode_cnt >= 100)
		{			
			s_State_wf_infactorymode = 1;
			// 切换厂测模式
			hf_evt_notify(HF_EVENT_FACTORY);
		}	
	}
	else
	{
		s_State_wf_infactorymode_cnt = 0;
	}

	// wifi模块需要重置配网
	if (g_wifi_usr_extfalg.bits.b_wf_reset == 1)
	{
		g_wifi_usr_extfalg.bits.b_wf_reset = 0;
		// 重置配网
		hf_evt_notify(HF_EVENT_RESET);
	}

	// 协议栈任务
	hf_protocol_stack_entry(&g_wifi_ctx, On_App_Control);

	// 断网检测， wifi模块不支持
	//wifi_lost_detect_task();
}

