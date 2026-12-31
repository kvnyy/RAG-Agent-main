/*************************************************
Copyright: chipsun 2021
File name: wifi_protocol.h
Author: 
Version: V00
Description:京东京造wifi模块的协议层

Others:
Log:20200611 初版
*************************************************/
#ifndef JDJZ_WIFI_PROTOCAL_H
#define JDJZ_WIFI_PROTOCAL_H
/*include--------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_uart2.h"
//#define C_wifi_model  2402
/*define---------------------------------------------------*/
#define C_WIFICONN_TIME   12000 //配网限制时间3min

#define C_UARTRxRST_TIME    3   //接收数据复位时间
#define C_RESEND_TIME		  	66	// 1S之后重发数据
#define C_SENDINVER_TIME   	3   // 接收到帧之后间隔45MS延时发送?
#define C_TXQUERY_CYCLE     33  //每5min发送一次全部数据

#define C_UARTTxRESEND_NUM    3  //指令重发的次数3次

#define C_QUERYTIME_PERIOD  900  //循环17S发送读取wifi模组模糊时间
/*协议参数*/
#define L_FIRMRX_LEN    320 //没转码之前发送的数据长度
#define L_RX_LENGTH			160 //接收缓存长度
#define L_FIRMTX_LEN    100 //没转码之前发送的数据长度
#define L_TX_LENGTH			200 //转码之后实际发送缓存长度

/*wifi 数据接收错误 15MS的时基*/
#define WIFI_UART_DISCONENCT_TIME    (2000)   //30s没有接收到数据判断为断网

/*单片机串口底层*/
#define WIF_UART							UART2_BUF         //串口寄存器
#define WIF_UART_TXISR_EN     UART2_TX_IE_EN    //发送中断使能
#define WIF_UART_TXISR_DIS    UART2_TX_IE_DN    //发送中断关闭
#define WIF_TX_IRFLAG_CLR     UART2_TX_FLAG_CLR //清中断标志位

/*WiFi协议定义*/
/*数据ID（属性ID）TAG*/
#define WIFITAG_OUTTDS    0X01 //出水TDS值
#define WIFITAG_ERRSTA    0X02 //故障状态
#define WIFITAG_WORKSTA   0X03 //工作状态
#define WIFITAG_CFLIFE    0X04 //CF滤芯寿命
#define WIFITAG_ROLIFE    0X05 //RO滤芯寿命
#define WIFITAG_FLASHSTA  0X06 //冲洗状态
#define WIFITAG_ERRVAL    0X07 //故障值
#define WIFITAG_ROWARN    0X08 //RO滤芯更换
#define WIFITAG_RORESET   0X09 //RO滤芯复位
#define WIFITAG_HANDCLR   0X0A //一键冲洗
#define WIFITAG_CFRESET   0X0B //CF滤芯复位
#define WIFITAG_CFWARN    0X0C //CF滤芯寿命提醒
#define WIFITAG_WATBREAK  0X0D //断水功能，超时屏蔽开关
#define WIFITAG_NOUSESW   0X0E //简单鲜活水功能开关
#define WIFITAG_HOLYSW    0X0F //鲜活水工能开关//零陈水
/*定义整机的当前工作状态*/
#define CURSTA_IDLE   0x01   //待机
#define CURSTA_WATER  0X02  //制水
#define CURSTA_ERROR  0X0D  //制水

/*定义整机的冲洗类型*/
#define CURFLASHTYPE_FIRST  0X02    //首次冲洗
#define CURFLASHTYPE_HOLYCLR  0X03  //鲜活水冲洗
#define CURFLASHTYPE_NOUSECLR 0X04  //8小时冲洗
#define CURFLASHTYPE_PCCCLR 0X05    //PCC复位冲洗
#define CURFLASHTYPE_ROCLR 0X06     //RO复位冲洗
#define CURFLASHTYPE_RESTCLR 0X07     //复位冲洗

/*WiFi模组下发网络状态*/
#define WIFI_ROUTEROFF  0X00 //路由器连接断开
#define WIFI_ROUTERCNOK  0X01 //路由器连接成功
#define WIFI_ROUTERINCN  0X02 //路由器连接中

/*查询WiFi状态*/
#define WIFI_STATUE_RAW  0X00 //wifi模组原始状态
#define WIFI_STATUE_INNET  0X01 //wifi模组正在配网
#define WIFI_STATUE_INROUTER  0X02 //wifi模组正在连接路由
#define WIFI_STATUE_CNOK  0X03 //wifi模组联网成功

/*云端状态*/
#define WIFI_CLOUD_OFF  0X00     //服务器断网
#define WIFI_CLOUD_CNNOK  0X01   //服务器连接成功
#define WIFI_CLOUD_BIND  0X02    //绑定通知
#define WIFI_CLOUD_UNBIND  0X03  //解绑通知

/*整机显示的WiFi状态*/
#define WIFI_DIS_OFF  0X00     //断网
#define WIFI_DIS_INCN  0X01    //联网中
#define WIFI_DIS_OKCN  0X02    //联网成功

/*wifi控制掩码和指令*/
typedef union{
	uint8_t bytes;
	struct{
		uint8_t F1_Reset : 1;    //bit0  CF滤芯复位
		uint8_t F2_Reset : 1;    //bit1  ROl滤芯复位
		uint8_t Water_Break :1;  //bit2  断水保护超时开关
		uint8_t NouseCLR_SW :1;  //bit3  简易鲜活水开关
		uint8_t HolyCLR_SW :1;   //bit4  首杯鲜活水开关\\零陈水开关
		uint8_t Wash_SW : 1;     //bit5  一键冲洗
		uint8_t reserve  : 2;    //预留 bit3-7
	}bits;
}Wifi_CmdMaketer_T;

/*发送的配置参数*/
enum{
	C_TXPERIODUP = 0,    //轮训固定时间发送数据 
	C_TXASKCMD,          //发送回复wifi的指令
	C_TXQUERYWIFIEXIST,  //查询WiFi是否存在
	C_TXQUERYWIFISTA,    //查询wifi的链接状态
	C_TXQUERYPKID,       //查询wifi的PKEY和PID
	C_TXSETPKID,         //设置wifi的PKEY和PID
	C_TXWIFITEST,        //WiFi测试指令
	C_TXSETWIFICFG,      //配网
	C_TXRESTARWIFI,      //重启网络
	C_TXRESETWIFI,       //恢复出厂设置
	C_TXCHKWIFIT,        //查询wifi的时间
	C_TXUPALDATA,        //上报全部数据
	C_TXUPTDSOUT,        //上报出水TDS值
	C_TXUPERROR,         //上报故障状态
  C_TXUPCURSTA,        //上报当前状态
	C_TXUPCFLIFE,        //上报CF滤芯的剩余寿命时间
	C_TXUPROLIFE,        //上报RO滤芯的剩余寿命时间
	C_TXUPRINSE,         //上报冲洗状态
	C_TXUPROREMAIN,      //上报RO滤芯更换提醒
	C_TXUPCFREMAIN,      //上报CF滤芯更换提醒
	C_TXSETCID,          //设置WIFI的cid
	C_TXSETBRAND,        //设置WIFI的brand
	C_TXSETSSID,         //设置WIFI的ssid
	C_TXSETUUID,         //设置WIFI的uuid
	C_TXSETPUBKEY,       //设置WIFI的pub_key
	C_TXSETPRIVATEKEY,   //设置WIFI的private_key
	C_TXSETCONFIG,
	C_TXUPPURWATERV,     //上报存水量
	C_TXUPWASTEWATERV,   //上报废水量
	C_TXUPDAYWATERV,     //上报当天水量
	C_TXPREDAYFLOW,      //上报前天出水量
  C_TXWAIT,            //发送等待重发
	C_TXINVE,            //接收之后间隔发送  	
};

/*wifi控制指令缓存L*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_Cmd_ack : 1;   //bit0        应答
		uint8_t b_WifiStat_q : 1;  //bit1      WiFi状态
		uint8_t b_WifiPK_q : 1;  //bit2        PK值
		uint8_t b_WifiTest_s :1;   //bit3	     WiFi测试
		uint8_t b_WifiCfg_s :1;   //bit4       WiFi配网
		uint8_t b_WifiRestar_s :1;   //bit5    重启
		uint8_t b_WifiReset_s :1;   //bit6		 恢复出厂设置
		uint8_t b_WifiChkTime_q :1;  //bit7    查询时间
	}bits;
}Wifi_CmdL_T;

/*wifi控制指令缓存M*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_AllData_up : 1;       //bit0     上报所有状态
		uint8_t b_TDSOUT_up :1;         //bit1     上报TDS值
		uint8_t b_ERROR_up :1;          //bit2     上报故障状态
		uint8_t b_CurSta_up : 1;        //bit3     上报工作状态
		uint8_t b_CFLife_up : 1;        //bit4     上报CF的寿命
		uint8_t b_ROLife_up : 1;         //bit5    上报RO的寿命
		uint8_t b_RinseSatate_up :1;    //bit6     上报冲洗状态
		uint8_t b_RORemind_up :1;       //bit7		 上报RO更换提醒
	}bits;
}Wifi_CmdM_T;

/*wifi控制指令缓存M*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_CFRemind_up : 1;     //bit0    上报CF更换提醒 
		uint8_t b_WifiCid_set : 1;
		uint8_t b_WifiBrand_set : 1;
		uint8_t b_WifiSoftap_ssid_set : 1;
		uint8_t b_WifiUuid_set : 1;
		uint8_t b_WifiPub_key_set : 1;
		uint8_t b_WifiPrivate_key_set : 1;
		uint8_t b_SETconfig : 1;  //bit1
	}bits;
}Wifi_CmdH_T;

///*wifi使用的标志位*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_WifiCfg_lock : 1;   //bit0 配网步骤锁  
		uint8_t b_SendCurSta_En : 1;  //bit1 发送当前状态使能
		uint8_t b_SendF1Data_En : 1;  //bit2 发送F1滤芯寿命使能
		uint8_t b_SendF2Data_En : 1;  //bit3 发送F2滤芯寿命使能
		uint8_t b_WifiRst_F1 :1;      //bit4 wifi模组下发复位F1指令
		uint8_t b_WifiRst_F2 :1;      //bit5 wifi模组下发复位F2指令
		uint8_t b_WifiTime_En :1;     //bit6 查询wifi模糊时间
		uint8_t b_WifiChkPid_En :1;   //bit7  WIFI上电发送的查询PID和PKEY	
	}bits;
}WIFI_Flag_T;
///*手动操作使用的标志位*/
typedef union
{
	uint8_t bytes;
	struct{
		uint8_t b_WifiCfg_En : 1;   //bit0 配网步骤锁  
		uint8_t b_WifiF1RST_U : 1;  //bit1 发送当前状态使能
		uint8_t b_WifiF2RST_U : 1;  //bit2 发送F1滤芯寿命使能
		uint8_t b_NouseSW_U : 1;    //bit3 发送F2滤芯寿命使能
		uint8_t b_HolySW_U :1;      //bit4 wifi模组下发复位F1指令
		uint8_t b_Water_Break_U :1; //bit5 wifi模组下发复位F2指令	
	}bits;
}HAND_Flag_T;
/*端点数据格式单字节*/
typedef struct{
	/*数据ID*/
	uint8_t data_id;
	/*数据长度+数据类型*/
	struct
		{
//			unsigned char high;
			unsigned char low;
		}data_len_t;
	/*单字节数据*/
	uint8_t data_v;
}DATA_FORMAT_ONE;

/*端点数据格式单字节*/
typedef struct{
	/*数据ID*/
	uint8_t data_id;
	/*数据长度+数据类型*/
	struct
		{
//			unsigned char high;
			unsigned char low;
		}data_len_t;
	/*四字节数据*/
	union{
		uint32_t uniDWord;
    uint8_t uniByte[4];
	}u32_data_val;		
}DATA_FORMAT_DWBYTE;

/*wifi模组的日历时间*/
typedef union
{
	uint8_t char_data[8];
	struct{
		uint8_t c_flag;       //.获取成功标志
		uint8_t c_year;      //.年
		uint8_t c_month;      //.月
		uint8_t c_day;        //.日 
		uint8_t c_hour;       //.时
		uint8_t c_minute;     //.分
		uint8_t c_second;     //.秒
		uint8_t c_week;       //.星期
	}calend_data;
}CALENDAR_T;

/*wifi配网状态*/


/*globle variable------------------------------------------*/
extern xdata Wifi_CmdL_T g_McuTxCmd_L;   //MCU发送的指令
extern xdata Wifi_CmdM_T g_McuTxCmd_M;   //MCU发送的指令
extern xdata Wifi_CmdH_T g_McuTxCmd_H;   //MCU发送的指令
//extern xdata WIFI_Flag_T g_WifiFlag;     //wifi协议使用到的标志位

extern xdata uint8_t g_Wifi_CNNSta;    //wifi联网状态
extern xdata uint8_t g_wificfg_step;   //wiif配网步骤
//extern xdata uint16_t g_wifiCnn_time;  //wifi联网时间
extern xdata CALENDAR_T g_Calendar_now; //从wifi中读取的日历时间
extern xdata uint8_t g_Wifi_ssid;      //wifi的SSID数值  
extern xdata HAND_Flag_T g_WIFIAPI_f; 
/*exported function----------------------------------------*/
void WIFI_CFG_Step(void);
void WIFI_Send_handle(void);
void WIFI_Receive_handle(void);
void WIFI_TX_Isr_callback(void);
void WIFI_RX_Isr_callback(uint8_t rx_data);
void WIFI_CFG_Step(void);
void WIFI_ReceiveRst(void); 
#endif