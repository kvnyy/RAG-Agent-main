/*************************************************
Copyright: chipsun 2021
File name: wifi_protocol.c
Author: 
Version: V00
Description:wifi模块的协议层

Others:
Log:20210104 初版
*************************************************/
/*include-------------------------------------------------*/
#include "..\USER_HALL\inc\jdjz_protocol.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\inc\app_wifi_app.h"
#include "..\USER_APP\inc\app_factory_test.h"
#include "..\USER_HALL\inc\quen.h"
#include "..\USER_HALL\inc\api_pwmbuzz_drv.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
#include "..\USER_APP\inc\app_ui_display.h"
#include "string.h"
/*define--------------------------------------------------*/
#define C_UARTRxRST_TIME    3 //接收数据复位时间
#define C_CHKWIFISTA_TIME   333 //5s查询一次wifi联网状态，15msd的时基

/*协议格式*/
#define	FRAME_SOP			0xC0   //头码
#define	FRAME_EOP			0xD0   //尾码

#define FRAMEDATA_C0	0XC0    //C0替换码
#define FRAMEDATA_DB	0XDB    //DB替换码
#define FRAMEDATA_D0	0XD0    //D0替换码

#define FRAMFORMAT_LEN 4   //固定的帧格式长度，包括头尾帧和命令字+校验码   

/*命令*/
#define CMD_HAVEWIFI       0X01    //wifi模组是否存在
#define CMD_WIFIRSTAR      0X02    //重启WiFi模组
#define CMD_WIFIRESET      0X03    //复位WiFi模组
#define CMD_WIFISETPK      0X04    //配置平台信息
#define CMD_WIFICNN_STA    0X11    //wifi模组网络状态下发
#define CMD_QUEWIFI_STA    0X12    //查询WiFi模组联网状态
#define CMD_WIFICFG        0X13    //配网指令
#define CMD_WIFICLOUD_STA  0X21    //下发云端状态
#define CMD_QUEWIFICLOUND  0X22    //查询wifi模组的服务器连接状态
#define CMD_QUEWIFIUNBIND  0X23    //解绑指令
#define CMD_QUEWIFIUTC     0X24    //查询UTC时间
#define CMD_PRODATA_UP     0X26    //上报属性数据


/*配网类型*/
#define WIFICFG_TYPE_DEFAULT  0X00  //默认配网方式 
#define WIFICFG_TYPE_KEY      0X01   //一键配网方式
#define WIFICFG_TYPE_AP       0X02   //热点配网
#define WIFICFG_TYPE_BLU      0X03   //蓝牙配网
#define WIFICFG_TYPE_MESH     0X04   //MESH配网
#define WIFICFG_TYPE_STOP     0XFF   //停止配网

/*数据类型,放在字节里面的高位，所以按一下设置*/
#define DTYPE_BYTE   0X00 //Byte或者BOOL类型
#define DTYPE_INT16  0X10 //Int16类型
#define DTYPE_UINT16  0X20 //UNInt16类型
#define DTYPE_INT32  0X30 //Int32类型
#define DTYPE_UINT32  0X40 //UNInt32类型
#define DTYPE_INT64  0X50 //Int64类型
#define DTYPE_UINT64  0X60 //UNInt64类型
#define DTYPE_FLOAT  0X70 //FLOAT类型
#define DTYPE_DFLOAT  0X80 //DOUBLE FLOAT类型
#define DTYPE_STRING  0X90 //STRING类型
#define DTYPE_BINARY  0XA0 //BINARY类型

unsigned char xdata tempbuf[100] = {0};
#if (C_wifi_model==2401) //用于配置平台信息
code uint8_t s_platfrom_cid[] = " {\"cid\":\"102004\"}";
code uint8_t s_platfrom_brand[] = " {\"brand\":\"569\"}";
code uint8_t s_platfrom_softap_ssid[] = " {\"softap_ssid\":\"JDBLE\"}";
code uint8_t s_platfrom_uuid[] = " {\"uuid\":\"D7744A\"}";
code uint8_t s_platfrom_pub_key[] = " {\"pub_key\":\"03DD5D09E85E65EABA8583BD84F0B7C51906987BA35A781DD47D513A30CFA94A02\"}";
code uint8_t s_platfrom_private_key[] = " {\"private_key\":\"AE7438307DF2FC7AD6E0C3CAD5306AA4A7E057099ADB081DF3F167197EC4AB11\"}";	
#elif (C_wifi_model==2402) //用于配置平台信息
code uint8_t s_platfrom_cid[] = " {\"cid\":\"102004\"}";
code uint8_t s_platfrom_brand[] = " {\"brand\":\"569\"}";
code uint8_t s_platfrom_softap_ssid[] = " {\"softap_ssid\":\"JDBLE\"}";
code uint8_t s_platfrom_uuid[] = " {\"uuid\":\"DEE5E8\"}";
code uint8_t s_platfrom_pub_key[] = " {\"pub_key\":\"0324D9956220EF3236F938DFB19745AB8B1751165C6A9F184D25C959DE214A76D7\"}";
code uint8_t s_platfrom_private_key[] = " {\"private_key\":\"96558A4E8CC78A1FF409ABC83C12648D3A65E6414FE210BD2BBD61ABC843F02D\"}";	
#elif (C_wifi_model==2403) //用于配置平台信息
code uint8_t s_platfrom_cid[] = " {\"cid\":\"102004\"}";
code uint8_t s_platfrom_brand[] = " {\"brand\":\"569\"}";
code uint8_t s_platfrom_softap_ssid[] = " {\"softap_ssid\":\"JDBLE\"}";
code uint8_t s_platfrom_uuid[] = " {\"uuid\":\"90F080\"}";
code uint8_t s_platfrom_pub_key[] = " {\"pub_key\":\"03410CF13D483CE6479CF317E5BCCFA700FD681E2B2EC999E936F007E38BDE8DA1\"}";
code uint8_t s_platfrom_private_key[] = " {\"private_key\":\"12BAC1581ED9C27150957F1B97E392A657199C2FA3399F126BFD06DFD8585567\"}";
#endif
code uint8_t CRC8_Table[256] = {
    0x00, 0x07, 0x0E, 0x09, 0x1C, 0x1B, 0x12, 0x15, 0x38, 0x3F,
    0x36, 0x31, 0x24, 0x23, 0x2A, 0x2D, 0x70, 0x77, 0x7E, 0x79,
    0x6C, 0x6B, 0x62, 0x65, 0x48, 0x4F, 0x46, 0x41, 0x54, 0x53,
    0x5A, 0x5D, 0xE0, 0xE7, 0xEE, 0xE9, 0xFC, 0xFB, 0xF2, 0xF5,
    0xD8, 0xDF, 0xD6, 0xD1, 0xC4, 0xC3, 0xCA, 0xCD, 0x90, 0x97,
    0x9E, 0x99, 0x8C, 0x8B, 0x82, 0x85, 0xA8, 0xAF, 0xA6, 0xA1,
    0xB4, 0xB3, 0xBA, 0xBD, 0xC7, 0xC0, 0xC9, 0xCE, 0xDB, 0xDC,
    0xD5, 0xD2, 0xFF, 0xF8, 0xF1, 0xF6, 0xE3, 0xE4, 0xED, 0xEA,
    0xB7, 0xB0, 0xB9, 0xBE, 0xAB, 0xAC, 0xA5, 0xA2, 0x8F, 0x88,
    0x81, 0x86, 0x93, 0x94, 0x9D, 0x9A, 0x27, 0x20, 0x29, 0x2E,
    0x3B, 0x3C, 0x35, 0x32, 0x1F, 0x18, 0x11, 0x16, 0x03, 0x04,
    0x0D, 0x0A, 0x57, 0x50, 0x59, 0x5E, 0x4B, 0x4C, 0x45, 0x42,
    0x6F, 0x68, 0x61, 0x66, 0x73, 0x74, 0x7D, 0x7A, 0x89, 0x8E,
    0x87, 0x80, 0x95, 0x92, 0x9B, 0x9C, 0xB1, 0xB6, 0xBF, 0xB8,
    0xAD, 0xAA, 0xA3, 0xA4, 0xF9, 0xFE, 0xF7, 0xF0, 0xE5, 0xE2,
    0xEB, 0xEC, 0xC1, 0xC6, 0xCF, 0xC8, 0xDD, 0xDA, 0xD3, 0xD4,
    0x69, 0x6E, 0x67, 0x60, 0x75, 0x72, 0x7B, 0x7C, 0x51, 0x56,
    0x5F, 0x58, 0x4D, 0x4A, 0x43, 0x44, 0x19, 0x1E, 0x17, 0x10,
    0x05, 0x02, 0x0B, 0x0C, 0x21, 0x26, 0x2F, 0x28, 0x3D, 0x3A,
    0x33, 0x34, 0x4E, 0x49, 0x40, 0x47, 0x52, 0x55, 0x5C, 0x5B,
    0x76, 0x71, 0x78, 0x7F, 0x6A, 0x6D, 0x64, 0x63, 0x3E, 0x39,
    0x30, 0x37, 0x22, 0x25, 0x2C, 0x2B, 0x06, 0x01, 0x08, 0x0F,
    0x1A, 0x1D, 0x14, 0x13, 0xAE, 0xA9, 0xA0, 0xA7, 0xB2, 0xB5,
    0xBC, 0xBB, 0x96, 0x91, 0x98, 0x9F, 0x8A, 0x8D, 0x84, 0x83,
    0xDE, 0xD9, 0xD0, 0xD7, 0xC2, 0xC5, 0xCC, 0xCB, 0xE6, 0xE1,
    0xE8, 0xEF, 0xFA, 0xFD, 0xF4, 0xF3};

/*globle variable------------------------------------------*/

xdata Wifi_CmdL_T g_McuTxCmd_L = {0x00};   //MCU发送的指令
xdata Wifi_CmdM_T g_McuTxCmd_M = {0x00};   //MCU发送的指令
xdata Wifi_CmdH_T g_McuTxCmd_H = {0x00};   //MCU发送的指令
xdata WIFI_Flag_T g_WifiFlag =   {0x00};     //wifi协议使用到的标志位
xdata HAND_Flag_T g_WIFIAPI_f = {0x00};   //手动操作使用到的标志位
xdata uint8_t g_Wifi_CNNSta = WIFI_DIS_OFF; //WIFICNN_FAIL; //wifi联网状态
xdata uint8_t g_wificfg_step = 0;   //wiif配网步骤
//xdata uint16_t g_wifiCnn_time = C_WIFICONN_TIME;  //wifi联网时间
xdata uint8_t g_Wifi_ssid;          //wifi的SSID数值
xdata uint8_t g_Wifi_sta;           //wifi的SSID数值
xdata uint8_t g_Wifi_cloud_sta;     //wifi的SSID数值

xdata CALENDAR_T g_Calendar_now = {0x01,0x07,0xd0,0x08,0x04,0x0b,0x20,0x02}; //从wifi中读取的日历时间
/*private variable----------------------------------------*/
static xdata uint16_t s_Rx2Order;                 //接收字节计数
static xdata uint16_t s_Tx2Order;                 //发送字节计数 
static xdata uint16_t s_Rx2data_len = 0;          //接收的数据长度

xdata uint8_t s_u8Rx2Buf[100];	   //转码后接收缓存
xdata uint8_t RX_ISR_BUF[L_RX_LENGTH];//接收缓存数组
xdata uint8_t s_u8FIRMRx2Buf[50]; //转码前接收缓存

xdata uint8_t s_u8Tx2Buf[L_TX_LENGTH];    //转码后发送缓存
xdata uint8_t s_u8FIRMTx2Buf[L_FIRMTX_LEN]; //转码前发送缓存发送缓存

static xdata uint8_t s_ReceiveTimeMS = 0;    //接收复位时间

static xdata uint16_t s_RX_Length = 7;		//当前接收帧的长度
static xdata uint16_t s_TX_Length = 0;	  //当前发送帧的长度

static xdata uint16_t s_TxFirmLen = 0;    //固定帧长度，包括发送
static xdata uint16_t s_RxFirmLen = 0;    //固定接收帧长

static xdata uint8_t s_McuTxCmd_buf = C_TXPERIODUP;   //MCU发送的指令缓存
static xdata uint8_t s_McuTxCmd_pre = C_TXPERIODUP; //MCU之前发送的指令缓存
static xdata uint8_t  s_ResendT_cnt = 0;   //重发计时
static xdata uint16_t  s_TxQueryCycle_cnt = 0; //查询数据发送周期
static xdata uint16_t  s_TxQueryCycle_cnt1 = 0; //查询数据发送周期
static xdata uint8_t  s_TxIntev_cnt = 0; //接收数据之后间隔多久重新发送 
static xdata uint8_t  s_Resend_numbers = 0;//重发次数

static xdata uint8_t s_MCURx_Cmd = 0;  //接收到的wifi指令
static xdata uint16_t s_MCURx_DataLen = 0; //接收到的总的端点数据长度
static xdata uint8_t s_DataTypeLen = 0; //接收到单字节或双字节的端点数据
static xdata uint16_t s_DataIndex = 0; //端点数据索引，第几个端点数据

static xdata uint8_t s_crc8_cksum = 0; //CRC8校验码计算

static xdata uint8_t s_wifibuf1,s_wifibuf2; //wifi协议计算的中间变量
static xdata uint16_t s_wifibuf5,s_wifibuf6,s_wifibuf7;//wifi协议计算的中间变量
static xdata uint32_t s_wifilong_buf; //长整形中间变量

static xdata CS_TwoByte_Type Int_UartBuff1 = {0x0000};//中间计算变量

static xdata DATA_FORMAT_ONE Dchar_UartBuf = {0x00,0x00,0x00};
static xdata DATA_FORMAT_DWBYTE Duint_UartBuf = {0x00,0x00,0x0000};

static xdata uint16_t Wifi_Disconnect_cnt = 0; //wifi多久没有没有连接判断为连接失败

static xdata uint16_t s_QureTime_cnt = 0;    //循环30S读取wifi模组模糊时间 
static xdata uint16_t s_QueryWifiSta_cnt = 0; //查询wifi状态时间计时
xdata int head = 0;
xdata int tail = 0;
xdata unsigned int headre[10] = {0}; //起始位置记录
xdata unsigned int tailre[10] = {0}; //结束位置记录
xdata unsigned char recount = 0;  //计入的位置的计数
xdata unsigned char cxcount = 0;  //已处理的位置的计数
xdata unsigned int RX_ISR_LEN = 0; //判断有效接收数据的长度
/*private bit---------------------------------------------*/
bit f_Receive2_suc = 0; //接收到一个完整帧的旗标
bit f_WifiRxing = 0;    //接收数据进行中
//bit s_f_switchcode_en = 0;//转码使能条件
/*function------------------------------------------------*/
void QueryWifi_StaFun(void); //发送查询wifi连接状态
void QueryWifi_CloundFun(void);//是否连上云端
void QueryWifi_existfun(void); //查询WiFi模组是否存在
void SetWifiCfg_Fun(void);  //设置wifi模组进入配网模式
void RestartWifi_Fun(void); //重启wifi模组
void ResetWifi_Fun1(void); //重新设置Wifi模组
void ResetWifi_Fun2(void); //重新设置Wifi模组
void QueryWifi_TimeFun(void);//查询wifi模糊时间
void UpOneByteData_Fun(void);//上传单字节数据
void UpDWordByteData_Fun(void);//上传四字节数据
void UpAlldata_Fun(void);//传所有的数据
void TxSwitchCode_DealFun(void); //换码处理函数
void RxDecode_DealFun(void); //接收数据的转码处理
void Uart2_Send_EnFun(void); //串口2发送数据使能
void SetWifiCID(void);    //设置平台CID信息
void SetWifiBRAND(void);    //设置平台BRAND信息
void SetWifiSOFTAP_SSID(void);    //设置平台SSID信息
void SetWifiUUID(void);    //设置平台UUID信息
void SetWifiPUB_KEY(void);    //设置平台PUBKEY信息
void SetWifiPRIVATE_KEY(void);    //设置平台PRIVATE信息
uint8_t wifi_crc8(uint8_t *p,uint8_t counter); //CRC8校验
static xdata uint8_t s_set_platfrom = 0;    //发送平台信息步棸
/**
*@ Description:发送平台配置信息
* @param req - none
* @param ind - none
* @return none 15ms时基
*/
void WIFI_Send_Platfrom(void)
{
	if(s_set_platfrom==0)
	{
		g_McuTxCmd_L.bits.b_Cmd_ack = 1;
	}
	else if(s_set_platfrom==1)
	{
		g_McuTxCmd_H.bits.b_WifiCid_set= 1;
	}
	else if(s_set_platfrom==2)
	{
		g_McuTxCmd_H.bits.b_WifiBrand_set= 1;
	}
	else if(s_set_platfrom==3)
	{
		g_McuTxCmd_H.bits.b_WifiSoftap_ssid_set = 1;
	}
	else if(s_set_platfrom==4)
	{
		g_McuTxCmd_H.bits.b_WifiUuid_set = 1;
	}
	else if(s_set_platfrom==5)
	{
		g_McuTxCmd_H.bits.b_WifiPub_key_set = 1;
	}
	else if(s_set_platfrom==6)
	{
		g_McuTxCmd_H.bits.b_WifiPrivate_key_set = 1;
	}
	else if(s_set_platfrom==7)
	{
		g_McuTxCmd_L.bits.b_WifiStat_q = 1;
	}
}
/**
*@ Description:发送参数配置
* @param req - none
* @param ind - none
* @return none 15ms时基
*/
void WIFI_Send_handle(void)
{	
	if(s_McuTxCmd_buf == C_TXPERIODUP)
	{
	  WIFI_Send_Platfrom();
	}
	if (s_McuTxCmd_buf == C_TXPERIODUP)
	{//发送指令并完成接收之后才能轮询发送数据
		  if (g_McuTxCmd_L.bytes)
			{
				if (g_McuTxCmd_L.bits.b_Cmd_ack)
				{
					g_McuTxCmd_L.bits.b_Cmd_ack = 0;
					s_McuTxCmd_buf = C_TXASKCMD;
				}
				else if (g_McuTxCmd_L.bits.b_WifiStat_q)
				{
					g_McuTxCmd_L.bits.b_WifiStat_q = 0;
					s_McuTxCmd_buf = C_TXQUERYWIFISTA;
				}
				else if (g_McuTxCmd_L.bits.b_WifiPK_q)
				{
					g_McuTxCmd_L.bits.b_WifiPK_q = 0;
					s_McuTxCmd_buf = C_TXSETPKID;
				}
				else if (g_McuTxCmd_L.bits.b_WifiTest_s)
				{
					g_McuTxCmd_L.bits.b_WifiTest_s = 0;
					s_McuTxCmd_buf = C_TXWIFITEST;
				}
				else if (g_McuTxCmd_L.bits.b_WifiCfg_s)
				{
					g_McuTxCmd_L.bits.b_WifiCfg_s = 0;
					s_McuTxCmd_buf = C_TXSETWIFICFG;
				}
				else if (g_McuTxCmd_L.bits.b_WifiRestar_s)
				{
					g_McuTxCmd_L.bits.b_WifiRestar_s = 0;
					s_McuTxCmd_buf = C_TXRESTARWIFI;
				}
				else if (g_McuTxCmd_L.bits.b_WifiReset_s)
				{
					g_McuTxCmd_L.bits.b_WifiReset_s = 0;
					s_McuTxCmd_buf = C_TXRESETWIFI;
				}
				else if(g_McuTxCmd_L.bits.b_WifiChkTime_q)
				{
					g_McuTxCmd_L.bits.b_WifiChkTime_q = 0;
					s_McuTxCmd_buf = C_TXCHKWIFIT;
				}
			}
			else if (g_McuTxCmd_M.bytes)
			{
				if (g_McuTxCmd_M.bits.b_AllData_up)
				{
					 if (g_Wifi_CNNSta >= WIFI_DIS_OKCN && s_set_platfrom>=7)
					 {
					   g_McuTxCmd_M.bits.b_AllData_up = 0;
					   s_McuTxCmd_buf = C_TXUPALDATA;
					 }
				}
				else if (g_McuTxCmd_M.bits.b_TDSOUT_up)
				{
					g_McuTxCmd_M.bits.b_TDSOUT_up = 0;
					s_McuTxCmd_buf = C_TXUPTDSOUT;
				}
				else if (g_McuTxCmd_M.bits.b_ERROR_up)
				{
					g_McuTxCmd_M.bits.b_ERROR_up = 0;
					s_McuTxCmd_buf = C_TXUPERROR;
				}	
				else if (g_McuTxCmd_M.bits.b_CurSta_up)
				{
					g_McuTxCmd_M.bits.b_CurSta_up = 0;
					s_McuTxCmd_buf = C_TXUPCURSTA;
				}	
				else if (g_McuTxCmd_M.bits.b_CFLife_up)
				{
					g_McuTxCmd_M.bits.b_CFLife_up = 0;
					s_McuTxCmd_buf = C_TXUPCFLIFE;
				}
				else if (g_McuTxCmd_M.bits.b_ROLife_up)
				{
					g_McuTxCmd_M.bits.b_ROLife_up = 0;
					s_McuTxCmd_buf = C_TXUPROLIFE;
				}	
				else if (g_McuTxCmd_M.bits.b_RinseSatate_up)
				{
					g_McuTxCmd_M.bits.b_RinseSatate_up = 0;
					s_McuTxCmd_buf = C_TXUPRINSE;
				}	
        else if (g_McuTxCmd_M.bits.b_RORemind_up)
				{
					g_McuTxCmd_M.bits.b_RORemind_up = 0;
					s_McuTxCmd_buf = C_TXUPROREMAIN;
				}					
			}
			else if (g_McuTxCmd_H.bytes)
			{
				if (g_McuTxCmd_H.bits.b_CFRemind_up)
				{
					g_McuTxCmd_H.bits.b_CFRemind_up = 0;
					s_McuTxCmd_buf = C_TXUPCFREMAIN;
				}	
        else if(g_McuTxCmd_H.bits.b_WifiCid_set)
				{
					g_McuTxCmd_H.bits.b_WifiCid_set = 0;
					s_McuTxCmd_buf = C_TXSETCID;
				}
				else if(g_McuTxCmd_H.bits.b_WifiBrand_set)
				{
					g_McuTxCmd_H.bits.b_WifiBrand_set = 0;
					s_McuTxCmd_buf = C_TXSETBRAND;
				}
				else if(g_McuTxCmd_H.bits.b_WifiSoftap_ssid_set)
				{
					g_McuTxCmd_H.bits.b_WifiSoftap_ssid_set = 0;
					s_McuTxCmd_buf = C_TXSETSSID;
				}
				else if(g_McuTxCmd_H.bits.b_WifiUuid_set)
				{
					g_McuTxCmd_H.bits.b_WifiUuid_set = 0;
					s_McuTxCmd_buf = C_TXSETUUID;
				}
				else if(g_McuTxCmd_H.bits.b_WifiPub_key_set)
				{
					g_McuTxCmd_H.bits.b_WifiPub_key_set = 0;
					s_McuTxCmd_buf = C_TXSETPUBKEY;
				}
				else if(g_McuTxCmd_H.bits.b_WifiPrivate_key_set)
				{
					g_McuTxCmd_H.bits.b_WifiPrivate_key_set = 0;
					s_McuTxCmd_buf = C_TXSETPRIVATEKEY;
				}
        else if(g_McuTxCmd_H.bits.b_SETconfig)
        {
					g_McuTxCmd_H.bits.b_SETconfig = 0;
					s_McuTxCmd_buf = C_TXSETCONFIG;
				}					
			}
			s_Resend_numbers = 0;
			s_ResendT_cnt = 0;
	}
	
	/*周期性发送数据*/
	if (g_WifiFlag.bits.b_WifiCfg_lock == 0)
	{//没有在执行配网流程
		/*每5S发送查询一次wifi是否在线，如果不在线，3小时之后*/
		/*发送重启指令*/
//		s_QueryWifiSta_cnt++;
//		if (s_QueryWifiSta_cnt >= C_CHKWIFISTA_TIME)
//		{//
//			s_QueryWifiSta_cnt = 0;
//			g_WifiFlag.bits.b_WifiCfg_lock = 1;
//		}
		 s_TxQueryCycle_cnt1++;
		 if (g_Wifi_CNNSta >= WIFI_DIS_OKCN)
		 {			
				/*循环30S发送查询wifi模糊时间*/
				s_QureTime_cnt++;
				if (s_QureTime_cnt >= C_QUERYTIME_PERIOD)
				{//发送查询wifi模糊时间
					s_QureTime_cnt = 0;
					g_McuTxCmd_L.bits.b_WifiChkTime_q = 1;
				}				
				/*循环发送全部数据*/
				s_TxQueryCycle_cnt++;
				if (s_TxQueryCycle_cnt ==  1)
				{//发送所有数据
					g_McuTxCmd_M.bits.b_AllData_up = 1;				
				}
				if (s_TxQueryCycle_cnt >= C_TXQUERY_CYCLE)
				{//1秒发送一次
					s_TxQueryCycle_cnt = 0;
				}		
				s_McuTxCmd_pre = C_TXPERIODUP;		
		}
		if(s_TxQueryCycle_cnt1==50)
		{
			g_McuTxCmd_L.bits.b_WifiPK_q = 1;
			s_McuTxCmd_pre = C_TXPERIODUP;	
		}
    if(s_TxQueryCycle_cnt1>100)
	  {
			s_TxQueryCycle_cnt1 = 0;
			g_McuTxCmd_L.bits.b_Cmd_ack = 1;
			s_McuTxCmd_pre = C_TXPERIODUP;	
		}	 
	}
	else
	{//执行配网动作
		s_TxQueryCycle_cnt = 0;
	}
//	if (s_McuTxCmd_buf == C_TXPERIODUP)
//	{//周期查询数据

//	}
//	else
	if (s_McuTxCmd_buf > C_TXPERIODUP)
		{//有数据在发送
//		s_TxQueryCycle_cnt = 0;
	 	switch(s_McuTxCmd_buf)
		{
			case C_TXUPALDATA:
				{//发送全部数据
				UpAlldata_Fun();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXSETWIFICFG:
				{//发送WiFi配置指令
				  ResetWifi_Fun1();
					//g_Wifi_CNNSta = WIFI_DIS_OFF;
					//SetWifiCfg_Fun();
				  s_McuTxCmd_pre = s_McuTxCmd_buf;
				  s_McuTxCmd_buf = C_TXINVE;					
			}break;
			case C_TXASKCMD:
				{//发送应答的数据
				QueryWifi_existfun();
				s_McuTxCmd_buf = C_TXINVE;					
			}break;	
			case C_TXQUERYPKID:
				{//发送查询PID和PKEY
				//	QueryPIDKey_Fun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;			
			case C_TXQUERYWIFISTA:
				{//发送查询wifi连接状态
				  QueryWifi_StaFun();
//				if (g_WIFIAPI_f.bits.b_WifiCfg_En)
//				{//手动配网的时候要重复发
//					s_McuTxCmd_pre = s_McuTxCmd_buf;
//					s_McuTxCmd_buf = C_TXINVE;					
//				}
//				else
//					{//每5S发送的时候不重复发
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;						
//				}				
			}break;	
			case C_TXSETPKID:
				{//发送设置PID和PKEY，要应答NB板发送的数据，所以优先级要高点
					QueryWifi_CloundFun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;	
			case C_TXRESTARWIFI:
				{//发送重启wifi
					RestartWifi_Fun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXRESETWIFI:
				{//发送重置wifi
					ResetWifi_Fun2();
					//g_Wifi_CNNSta = WIFI_DIS_OFF;
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXCHKWIFIT:
				{//查询wifi时间
					QueryWifi_TimeFun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;				
			case C_TXUPCURSTA:
				{//发送当前状态值				
					Duint_UartBuf.data_id = WIFITAG_WORKSTA; //4.数据ID
					Duint_UartBuf.data_len_t.low = 0x04;//6.数据长度低字节	
          if(g_State_Work == C_WorkState_Water)
					{
						 Duint_UartBuf.u32_data_val.uniByte[0] = 0x02;
					   Duint_UartBuf.u32_data_val.uniByte[1] = 0x00;
					   Duint_UartBuf.u32_data_val.uniByte[2] = 0x00;
					   Duint_UartBuf.u32_data_val.uniByte[3] = 0x00;
					}
          else
          {
						 Duint_UartBuf.u32_data_val.uniByte[0] = 0x01;
					   Duint_UartBuf.u32_data_val.uniByte[1] = 0x00;
					   Duint_UartBuf.u32_data_val.uniByte[2] = 0x00;
					   Duint_UartBuf.u32_data_val.uniByte[3] = 0x00;
					}						
          UpDWordByteData_Fun();					
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXUPCFREMAIN:
				{//发送CF剩余时间
					Duint_UartBuf.data_id = WIFITAG_CFLIFE; //4.数据ID
					Duint_UartBuf.data_len_t.low = 0x04;//6.数据长度低字节
					Duint_UartBuf.u32_data_val.uniByte[0] = g_F1_Percent;
					Duint_UartBuf.u32_data_val.uniByte[1] = 0x00;
					Duint_UartBuf.u32_data_val.uniByte[2] = 0x00;
					Duint_UartBuf.u32_data_val.uniByte[3] = 0x00;																	
					UpDWordByteData_Fun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXUPROREMAIN:
				{//发送RO 剩余时间
					Duint_UartBuf.data_id = WIFITAG_ROLIFE; //4.数据ID
					Duint_UartBuf.data_len_t.low = 0x04;//6.数据长度低字节
					Duint_UartBuf.u32_data_val.uniByte[0] = g_F2_Percent;
					Duint_UartBuf.u32_data_val.uniByte[1] = 0x00;
					Duint_UartBuf.u32_data_val.uniByte[2] = 0x00;
					Duint_UartBuf.u32_data_val.uniByte[3] = 0x00;																			
					UpDWordByteData_Fun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXUPTDSOUT:
				{//发送出水TDS值
					Duint_UartBuf.data_id = WIFITAG_OUTTDS; //4.数据ID
					Duint_UartBuf.data_len_t.low = 0x04;//6.数据长度低字节
          Duint_UartBuf.u32_data_val.uniByte[0] = (TDSOUT_Param.TDS_Value&0x00ff);
					Duint_UartBuf.u32_data_val.uniByte[1] = (TDSOUT_Param.TDS_Value&0xff00)>>8;	
          Duint_UartBuf.u32_data_val.uniByte[2] = 0x00;
					Duint_UartBuf.u32_data_val.uniByte[3] = 0x00;					
					UpDWordByteData_Fun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXUPERROR:
				{//发送故障状态
					Duint_UartBuf.data_id = WIFITAG_ERRSTA; //4.数据ID
					Duint_UartBuf.data_len_t.low = 0x04;//6.数据长度低字节
					if(g_Error_Flag & cf_Error3)
					{//漏水故障
            Duint_UartBuf.u32_data_val.uniByte[0] = 2;
					}
					else if ((g_Error_Flag & cf_Error1) || F_WaterOverTime)
	        {//超时	
						Duint_UartBuf.u32_data_val.uniByte[0] = 43;
					}
					else if (g_Error_Flag & cf_Error2)
					{//频繁启停
						Duint_UartBuf.u32_data_val.uniByte[0] = 46;
					}
					else if (g_Error_Flag & cf_Error6)
					{//低温故障
						Duint_UartBuf.u32_data_val.uniByte[0] = 47;
					}
					else if (g_F_RX_Error)
					{//通讯故障
						Duint_UartBuf.u32_data_val.uniByte[0] = 29;
					}
					else
					{
						s_u8FIRMTx2Buf[10] = 0;
					}
					Duint_UartBuf.u32_data_val.uniByte[1] = 0x00;	
          Duint_UartBuf.u32_data_val.uniByte[2] = 0x00;
					Duint_UartBuf.u32_data_val.uniByte[3] = 0x00;
					UpDWordByteData_Fun();
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;
			case C_TXUPRINSE:
				{//发送冲洗状态
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
			}break;	
			case C_TXSETCID:
				{//发送配置信息CID
					s_McuTxCmd_pre = s_McuTxCmd_buf;
					s_McuTxCmd_buf = C_TXINVE;
					SetWifiCID();
			}break;
      case C_TXSETBRAND:
			{//发送配置信息BRAND
				SetWifiBRAND();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;				
			}break;	
      case C_TXSETSSID:
			{////发送配置信息SSID
				SetWifiSOFTAP_SSID();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;				
			}break;	
			case C_TXSETUUID:
			{////发送配置信息SSID
				SetWifiUUID();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;				
			}break;	
      case C_TXSETPUBKEY:
			{//发送配置信息PUBKEY
				SetWifiPUB_KEY();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;				
			}break;	
      case C_TXSETPRIVATEKEY:
			{//发送配置信息PRIVATEKEY
				SetWifiPRIVATE_KEY();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;				
			}break;		
      case C_TXSETCONFIG:
			{//发送CONFIG
				SetWifiCfg_Fun();
				s_McuTxCmd_pre = s_McuTxCmd_buf;
				s_McuTxCmd_buf = C_TXINVE;				
			}break;				
			case C_TXWAIT:
			{//等待重发
				s_ResendT_cnt++;
				if (s_ResendT_cnt >= C_RESEND_TIME)
				{
					s_ResendT_cnt = 0;
//					if (s_Resend_numbers < C_UARTTxRESEND_NUM)
//					{//数据重发3次
						s_McuTxCmd_buf = s_McuTxCmd_pre;
//						s_Resend_numbers++;
//					}
//					else
//					{
//						s_McuTxCmd_buf = C_TXPERIODUP;
//					}
				}
			}break;	
			case C_TXINVE:
			{
				s_TxIntev_cnt++;
				if (s_TxIntev_cnt >= C_SENDINVER_TIME)
				{
					s_TxIntev_cnt = 0;
					s_McuTxCmd_buf = C_TXPERIODUP;
				}
			}break;		
		}		
	}	
}
/*
#define CMD_HAVEWIFI       0X01    //wifi模组是否存在
#define CMD_WIFIRSTAR      0X02    //重启WiFi模组
#define CMD_WIFIRESET      0X03    //复位WiFi模组
#define CMD_WIFISETPK      0X04    //配置平台信息
#define CMD_WIFICNN_STA    0X11    //wifi模组网络状态下发
#define CMD_QUEWIFI_STA    0X12    //查询WiFi模组联网状态
#define CMD_WIFICFG        0X13    //配网指令
#define CMD_WIFICLOUD_STA  0X21    //下发云端状态
#define CMD_QUEWIFICLOUND  0X22    //查询wifi模组的服务器连接状态
#define CMD_QUEWIFIUNBIND  0X23    //解绑指令
#define CMD_QUEWIFIUTC     0X24    //查询UTC时间
#define CMD_PRODATA_UP     0X26    //上报属性数据
*/
/**
*@ Description:接收数据处理
* @param req - none
* @param ind - none
* @return none 15ms时基
*/
void WIFI_Receive_handle(void)
{
	int i = 0;
	unsigned int length = 0;
	unsigned char temp1 = 0,temp2 = 0;
	QLEN(head,tail,&RX_ISR_LEN,L_RX_LENGTH);
	if(RX_ISR_LEN>=5)
	{
		for(i=0;i<RX_ISR_LEN;i++)
		{
			GETQ(RX_ISR_BUF,head,tail,&temp1,i,L_RX_LENGTH);
			if((temp1==0xC0) && recount<10)
			{
				headre[recount] = (head+i)%L_RX_LENGTH;
			}
			if((temp1==0xD0) && recount<10)
			{
				tailre[recount] = (head+i+1)%L_RX_LENGTH;
				recount++;
				if(recount>=10)
				{
					recount = 10;
				}
			}
		}
	  if(recount>0)
		{
		  head = (tailre[recount-1])%L_RX_LENGTH;
		  if(recount<=10 && tailre[recount-1] == tail)
		  {
		    head = tail;
		  }
		}
  }
	/*WiFi断开连接判断*/
	Wifi_Disconnect_cnt++;
  if (Wifi_Disconnect_cnt >= WIFI_UART_DISCONENCT_TIME)
	{//
		Wifi_Disconnect_cnt = WIFI_UART_DISCONENCT_TIME;
		g_Wifi_CNNSta = WIFI_DIS_OFF;
	}
  /*接收数据成功处理*/
	if(cxcount<recount)
	{
		s_ReceiveTimeMS = 0;
		QLEN(headre[cxcount],tailre[cxcount],&length,L_RX_LENGTH);
		s_Rx2data_len = length;
		for(i=0;i<=length;i++)
		{
			GETQ(RX_ISR_BUF,headre[cxcount],tailre[cxcount],&s_u8FIRMRx2Buf[i],i,L_RX_LENGTH);//数据长度高八位
		}
		/*解码接收到的数据*/
		RxDecode_DealFun();
		/*计算接收数据的校验值*/
		s_wifibuf1 = wifi_crc8(&s_u8Rx2Buf[2],(s_RxFirmLen - FRAMFORMAT_LEN));
		if (s_wifibuf1 == s_u8Rx2Buf[s_RxFirmLen-2])
		{//校验码正确
			s_TxQueryCycle_cnt = 2;
			g_McuTxCmd_M.bits.b_AllData_up = 0;			
			switch(s_u8Rx2Buf[1])   ///判断命令
			{
				case CMD_HAVEWIFI:
				{//wifi模组是否存在 0x01
					if(s_set_platfrom == 0)
					s_set_platfrom = 1;
					s_McuTxCmd_buf = C_TXINVE;
					/*测试WiFi串口的完整性*/
					g_facwifi_uart_ok_f = 1;
				}break;
				case CMD_WIFIRSTAR:
				{//重启WiFi模组 0x02
					s_McuTxCmd_buf = C_TXINVE;
				}break;
				case CMD_WIFIRESET:
				{//复位WiFi模组 0x03
					if(s_u8Rx2Buf[2] == 0x00)
					{
						g_McuTxCmd_H.bits.b_SETconfig = 1;
					}
					s_McuTxCmd_buf = C_TXINVE;
				}break;
				case CMD_WIFISETPK:
				{//配置平台信息0x04
					if(s_u8Rx2Buf[2]==0x01)
					{
						
					}
					else
					{
						s_set_platfrom++;
						if(s_set_platfrom>=7)
						{
							s_set_platfrom = 7;
						}
					}
					s_McuTxCmd_buf = C_TXINVE;
				}break;
				case CMD_WIFICNN_STA:
				{//wifi模组网络状态下发	0x11	
          if(s_u8Rx2Buf[2]==0x00)
          {
						g_Wifi_CNNSta = WIFI_DIS_OFF;
						wifi_off = 0;
					}						
					s_McuTxCmd_buf = C_TXINVE;
				}break;
				case CMD_QUEWIFI_STA:
				{//查询WiFi模组联网状态		0x12	
					s_set_platfrom = 8;
          if(s_u8Rx2Buf[2]==0x00 || s_u8Rx2Buf[2]==0x01)
          {
						g_McuTxCmd_H.bits.b_SETconfig = 1;
					}					
					s_McuTxCmd_buf = C_TXINVE;
				}break;
				case CMD_WIFICFG:
				{//配网指令 0x13
					if(s_u8Rx2Buf[2]==0x00)
					{
						g_Wifi_CNNSta = WIFI_DIS_INCN;
						wifi_off = 0;
					}
          s_McuTxCmd_buf = C_TXINVE;					
				}break;
				case CMD_WIFICLOUD_STA:
				{//下发云端状态 0x21
					if(s_u8Rx2Buf[3]==0x01)
					{
						g_Wifi_CNNSta = WIFI_DIS_OKCN;
					}
					else if(s_u8Rx2Buf[3]==0x00 || s_u8Rx2Buf[3]==0x03)
					{
						g_Wifi_CNNSta = WIFI_DIS_OFF;
						if(s_u8Rx2Buf[3] == 0x03)
						{
						  g_McuTxCmd_L.bits.b_WifiCfg_s = 1;
							g_Wifi_CNNSta = WIFI_DIS_INCN;
						}
					}	
					s_McuTxCmd_buf = C_TXINVE;
				}break;	
				case CMD_QUEWIFICLOUND:
				{//查询wifi模组的服务器连接状态	0x22		
          if(s_u8Rx2Buf[3]==0x01)
					{
						g_Wifi_CNNSta = WIFI_DIS_OKCN;
					}
//          else
//					{
//						if(g_Wifi_CNNSta == WIFI_DIS_OKCN)
//						g_Wifi_CNNSta = WIFI_DIS_OFF;
//					}						
					s_McuTxCmd_buf = C_TXINVE;
				}break;	
				case CMD_QUEWIFIUNBIND:
				{//解绑指令	0x23	
					g_McuTxCmd_L.bits.b_WifiCfg_s = 1;
				  s_McuTxCmd_buf = C_TXINVE;
				}break;	
				case CMD_QUEWIFIUTC:
				{//查询UTC时间 0x24
					if(s_u8Rx2Buf[2] == 0x01)
					{
						g_Calendar_now.calend_data.c_flag = s_u8Rx2Buf[2];
						g_Calendar_now.calend_data.c_year = s_u8Rx2Buf[3];
						g_Calendar_now.calend_data.c_month = s_u8Rx2Buf[4];
						g_Calendar_now.calend_data.c_day = s_u8Rx2Buf[5];
						if(s_u8Rx2Buf[6]<14)
						g_Calendar_now.calend_data.c_hour = s_u8Rx2Buf[6]+8;
						else
						g_Calendar_now.calend_data.c_hour = (s_u8Rx2Buf[6]+8)-24;	
						g_Calendar_now.calend_data.c_minute = s_u8Rx2Buf[7];
						g_Calendar_now.calend_data.c_second = s_u8Rx2Buf[8];
						g_Calendar_now.calend_data.c_week = s_u8Rx2Buf[9];
					}
					else
					g_Calendar_now.calend_data.c_flag = 0;
				  s_McuTxCmd_buf = C_TXINVE;
				}break;
				case CMD_PRODATA_UP:
				{//下发属性数据 0x26
					switch(s_u8Rx2Buf[2])
					{
						case WIFITAG_HANDCLR:
						{//一键冲洗0x0a
							if(s_u8Rx2Buf[4] == 0x00)
							{//关闭
								g_FilterClrTimer = 0;
								g_WIFIUse_flag.bits.b_keyclr_app_f = 0;
							}
							else if(s_u8Rx2Buf[4] == 0x01)
							{//开启
								g_FilterClrTimer = C_WorkClrTimer_20s;
								g_WIFIUse_flag.bits.b_keyclr_app_f = 1;
							}
						}break;
						case WIFITAG_CFRESET:
						{//CF复位0x0b
							if(s_u8Rx2Buf[4] == 0x00)
							{//关闭
								
							}
							else if(s_u8Rx2Buf[4] == 0x01)
							{//开启
								g_RstFilter_cmd |= C_RST_CF_FILTER;
							}
						}break;
						case WIFITAG_RORESET:
						{//RO复位0x09
							if(s_u8Rx2Buf[4] == 0x00)
							{//关闭
								
							}
							else if(s_u8Rx2Buf[4] == 0x01)
							{//开启
								g_RstFilter_cmd |= C_RST_RO_FILTER;
							}
						}break;
						case WIFITAG_WATBREAK:
						{//断水保护0x0d
							if(s_u8Rx2Buf[4] == 0x00)
							{//关闭
								g_KeyType |= SHIELDPROTECT_OK;
								BuzzConfig_fun(3,10,2);	
							}
							else if(s_u8Rx2Buf[4] == 0x01)
							{//开启
								g_KeyType &= ~SHIELDPROTECT_OK;
								BuzzConfig_fun(30,1,1);
							}
						}break;
						case WIFITAG_NOUSESW:
						{//简单鲜活水保护0x0e
							if(s_u8Rx2Buf[4] == 0x00)
							{//关闭
								g_KeyType |= SHIELDNOUSERCLR_OK;
								BuzzConfig_fun(3,10,2);
							}
							else if(s_u8Rx2Buf[4] == 0x01)
							{//开启		
								g_KeyType &= ~SHIELDNOUSERCLR_OK;
								BuzzConfig_fun(30,1,1);
							}
						}break;
						case WIFITAG_HOLYSW:
						{//零陈水保护0x0f
							if(s_u8Rx2Buf[4] == 0x00)
							{//关闭
								g_KeyType |= SHIELDHOLYCLR_OK;
								BuzzConfig_fun(3,10,2); 
							}
							else if(s_u8Rx2Buf[4] == 0x01)
							{//开启	
								g_KeyType &= ~SHIELDHOLYCLR_OK;
								BuzzConfig_fun(30,1,1);
							}
						}break;
						default :
				    break;
					}
					s_McuTxCmd_buf = C_TXINVE;
				}break;
				default :
				break;
			}
		}
		else
		{//校验码错误
			
		}
		f_Receive2_suc = 0;
		Wifi_Disconnect_cnt = 0;
    f_WifiRxing = 0;	
		cxcount++;
		if(cxcount>=recount)
		{
		 headre[0] = tailre[cxcount-1];
		 if(recount>0)
		 head = (tailre[recount-1])%L_RX_LENGTH;
		 cxcount =0;
		 recount = 0;
	  }
	} 
  QLEN(head,tail,&RX_ISR_LEN,L_RX_LENGTH);
	if(RX_ISR_LEN>=L_RX_LENGTH)
	{
			cxcount =0;
		  recount = 0;
		  head = tail;
	}	
}

/*WIFI_ReceiveRst 
*@description:多久没接收到下一帧数据复位接收参数，放在4模式的时基里面,原来放在15ms的时基里面，发现有可能
*造成接收处理异常，复位的时间太长了，这个复位是2个字节的接收间隔。
*@param:none      
*@param:none
*@return:none
*/
void WIFI_ReceiveRst(void)
{
 	/*接收复位计时*/
		if (f_WifiRxing)
		{
			s_ReceiveTimeMS++;
			if (s_ReceiveTimeMS >= C_UARTRxRST_TIME)
			{//开始接收数据12ms内没有接收完成认为超时，复位
				s_ReceiveTimeMS = 0;
				f_WifiRxing = 0;
				s_Rx2Order = 0;
			}
		}		
}

/*QueryWifi_existfun 
*@description:查询WiFi模组是否存在
*@param:none      
*@param:none
*@return:none
*/
void QueryWifi_existfun(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_HAVEWIFI; //
	s_u8FIRMTx2Buf[2] = 0x00;
	s_u8FIRMTx2Buf[3] = 0x00;
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP; //5.尾码
  Uart2_Send_EnFun();	
}
/*QueryWifi_StaFun 
*@description:查询wifi连接状态
*@param:none      
*@param:none
*@return:none
*/
void QueryWifi_StaFun(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_QUEWIFI_STA; //1.数据长度.h
	s_u8FIRMTx2Buf[2] = 0x00; //2.
  s_u8FIRMTx2Buf[3] = 0x00; //3.
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP;//5.尾码
  Uart2_Send_EnFun();	
}

/*QueryWifi_TimeFun 
*@description:查询wifi模糊时间
*@param:none      
*@param:none
*@return:none
*/
void QueryWifi_TimeFun(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_QUEWIFIUTC; //1.命令.h
	s_u8FIRMTx2Buf[2] = 0x01; //2..l
  s_u8FIRMTx2Buf[3] = 0x07;
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP;//5.尾码
  Uart2_Send_EnFun();		
}

/*SetWifiCfg_Fun 
*@description:设置wifi模组进入配网模式
*@param:none      
*@param:none
*@return:none
*/
void SetWifiCfg_Fun(void)
{
	s_TxFirmLen = 8;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFICFG; //1.数据指令
	s_u8FIRMTx2Buf[2] = 0x02; //2.cloud.code
  s_u8FIRMTx2Buf[3] = 0x03; //3.type
	s_u8FIRMTx2Buf[4] = 0x78;//4.timeout.h
	s_u8FIRMTx2Buf[5] = 0x00;//5.timeout.l
	s_u8FIRMTx2Buf[6] = wifi_crc8(&s_u8FIRMTx2Buf[2],(s_TxFirmLen - FRAMFORMAT_LEN));//6.校验.l	
	s_u8FIRMTx2Buf[7] = FRAME_EOP;//7.尾码
	TxSwitchCode_DealFun(); //转码
  Uart2_Send_EnFun();		
}

/*RestartWifi_Fun 
*@description:重启wifi模组
*@param:none      
*@param:none
*@return:none
*/
void RestartWifi_Fun(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFIRSTAR; //1.命令
	s_u8FIRMTx2Buf[2] = 0x00; //2.
  s_u8FIRMTx2Buf[3] = 0x00; //3.校验
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP;//5.尾码
  Uart2_Send_EnFun();		
}

/*ResetWifi_Fun 
*@description:复位Wifi模组
*@param:none      
*@param:none
*@return:none
*/
void ResetWifi_Fun1(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFIRESET; //1.命令.h
	s_u8FIRMTx2Buf[2] = 0x01; //2..l
  s_u8FIRMTx2Buf[3] = 0x07; //3.校验
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP;//5.尾码
  Uart2_Send_EnFun();		
}	

/*ResetWifi_Fun 
*@description:复位Wifi模组
*@param:none      
*@param:none
*@return:none
*/
void ResetWifi_Fun2(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFIRESET; //1.命令.h
	s_u8FIRMTx2Buf[2] = 0x02; //2..l
  s_u8FIRMTx2Buf[3] = 0x0e; //3.校验
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP;//5.尾码
  Uart2_Send_EnFun();		
}	
/*UpOneByteData_Fun 
*@description:上传单字节数据
*@param:none      
*@param:none
*@return:none
*/
void UpOneByteData_Fun(void)
{
	s_TxFirmLen = 7;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_PRODATA_UP; //1.命令.h
	s_u8FIRMTx2Buf[2] = Dchar_UartBuf.data_id; //4.数据ID
	s_u8FIRMTx2Buf[3] = Dchar_UartBuf.data_len_t.low;//6.数据长度低字节
  s_u8FIRMTx2Buf[4] = Dchar_UartBuf.data_v;	//7.数据值
	s_u8FIRMTx2Buf[5] = wifi_crc8(&s_u8FIRMTx2Buf[2],(s_TxFirmLen - FRAMFORMAT_LEN));//8.校验
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[6] = FRAME_EOP;//9.尾码
  Uart2_Send_EnFun();		
}

/*UpTwoByteData_Fun 
*@description:上传四字节数据
*@param:none      
*@param:none
*@return:none
*/
void UpDWordByteData_Fun(void)
{
	s_TxFirmLen = 10;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
  s_u8FIRMTx2Buf[1] = CMD_PRODATA_UP; //3.指令
	s_u8FIRMTx2Buf[2] = Duint_UartBuf.data_id; //4.数据ID
	s_u8FIRMTx2Buf[3] = Duint_UartBuf.data_len_t.low;//6.数据长度低字节
  s_u8FIRMTx2Buf[4] = Duint_UartBuf.u32_data_val.uniByte[0]; //7.数据值
  s_u8FIRMTx2Buf[5] = Duint_UartBuf.u32_data_val.uniByte[1]; //7.数据值
  s_u8FIRMTx2Buf[6] = Duint_UartBuf.u32_data_val.uniByte[2]; //7.数据值
  s_u8FIRMTx2Buf[7] = Duint_UartBuf.u32_data_val.uniByte[3]; //7.数据值		
	s_u8FIRMTx2Buf[8] = wifi_crc8(&s_u8FIRMTx2Buf[2],(s_TxFirmLen - FRAMFORMAT_LEN));//9.校验
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[9] = FRAME_EOP;//10.尾码
  Uart2_Send_EnFun();		
}

/*QueryWifi_CloundFun 
*@description:链接上云端
*@param:none      
*@param:none
*@return:none
*/
void QueryWifi_CloundFun(void)
{
	s_TxFirmLen = 5;
	s_TX_Length = s_TxFirmLen;
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_QUEWIFICLOUND; //1.命令
	s_u8FIRMTx2Buf[2] = 0x02; //2.clound.code  京东云
  s_u8FIRMTx2Buf[3] = 0x0E; //3.校验
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[4] = FRAME_EOP;//5.尾码
  Uart2_Send_EnFun();		
}
/*SetWifiCID
*@description:设置平台CID信息
*@param:none      
*@param:none
*@return:none
*/
void SetWifiCID(void)
{
	unsigned char i = 0;
  s_TxFirmLen = strlen(s_platfrom_cid);
	s_TX_Length = s_TxFirmLen+4;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		tempbuf[i] = s_platfrom_cid[i];
	}
	tempbuf[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFISETPK; //1.命令
	s_u8FIRMTx2Buf[s_TX_Length-2] = wifi_crc8(&tempbuf,s_TxFirmLen);//8.校验WifiData_CRCCheckFun(s_platfrom_cid);
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;
	Uart2_Send_EnFun();	
}
/*SetWifiBRAND
*@description:设置平台BRAND信息
*@param:none      
*@param:none
*@return:none
*/
void SetWifiBRAND(void)
{
	unsigned char i = 0;
  s_TxFirmLen = strlen(s_platfrom_brand);
	s_TX_Length = s_TxFirmLen+4;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		tempbuf[i] = s_platfrom_brand[i];
	}
	tempbuf[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	//s_platfrom_brand[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFISETPK; //1.命令
	s_u8FIRMTx2Buf[s_TX_Length-2] =wifi_crc8(&tempbuf,s_TxFirmLen);// WifiData_CRCCheckFun(s_platfrom_brand);
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;
	Uart2_Send_EnFun();	
}
/*SetWifiSOFTAP_SSID
*@description:设置平台BRAND信息
*@param:none      
*@param:none
*@return:none
*/
void SetWifiSOFTAP_SSID(void)
{
	unsigned char i = 0;
  s_TxFirmLen = strlen(s_platfrom_softap_ssid);
	s_TX_Length = s_TxFirmLen+4;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		tempbuf[i] = s_platfrom_softap_ssid[i];
	}
	tempbuf[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	//s_platfrom_softap_ssid[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFISETPK; //1.命令
	s_u8FIRMTx2Buf[s_TX_Length-2] = wifi_crc8(&tempbuf,s_TxFirmLen);//WifiData_CRCCheckFun(s_platfrom_softap_ssid);
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;
	Uart2_Send_EnFun();	
}
/*SetWifiUUID
*@description:设置平台UUID信息
*@param:none      
*@param:none
*@return:none
*/
void SetWifiUUID(void)
{
	unsigned char i = 0;
  s_TxFirmLen = strlen(s_platfrom_uuid);
	s_TX_Length = s_TxFirmLen+4;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		tempbuf[i] = s_platfrom_uuid[i];
	}
	tempbuf[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	//s_platfrom_pub_key[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFISETPK; //1.命令
	s_u8FIRMTx2Buf[s_TX_Length-2] = wifi_crc8(&tempbuf,s_TxFirmLen);// WifiData_CRCCheckFun(s_platfrom_pub_key);
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;
	Uart2_Send_EnFun();	
}
/*SetWifiSOPUB_KEY
*@description:设置平台BRAND信息
*@param:none      
*@param:none
*@return:none
*/
void SetWifiPUB_KEY(void)
{
	unsigned char i = 0;
  s_TxFirmLen = strlen(s_platfrom_pub_key);
	s_TX_Length = s_TxFirmLen+4;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		tempbuf[i] = s_platfrom_pub_key[i];
	}
	tempbuf[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	//s_platfrom_pub_key[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFISETPK; //1.命令
	s_u8FIRMTx2Buf[s_TX_Length-2] = wifi_crc8(&tempbuf,s_TxFirmLen);// WifiData_CRCCheckFun(s_platfrom_pub_key);
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;
	Uart2_Send_EnFun();	
}

/*SetWifiPRIVATE_KEY
*@description:设置平台private_key信息
*@param:none      
*@param:none
*@return:none
*/
void SetWifiPRIVATE_KEY(void)
{
	unsigned char i = 0;
  s_TxFirmLen = strlen(s_platfrom_private_key);
	s_TX_Length = s_TxFirmLen+4;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		tempbuf[i] = s_platfrom_private_key[i];
	}
	tempbuf[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	//s_platfrom_private_key[0] = 0x02;
	for(i = 0;i<s_TxFirmLen;i++)
	{
		s_u8FIRMTx2Buf[2+i] = tempbuf[i];
	}
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
	s_u8FIRMTx2Buf[1] = CMD_WIFISETPK; //1.命令
	s_u8FIRMTx2Buf[s_TX_Length-2] = wifi_crc8(&tempbuf,s_TxFirmLen);//WifiData_CRCCheckFun(s_platfrom_private_key);
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;
	Uart2_Send_EnFun();	
}

/*UpAlldata_Fun 
*@description:传所有的数据
*@param:none      
*@param:none
*@return:none
*/
void UpAlldata_Fun(void)
{
	s_TxFirmLen = 4;               //指令和校验码+头码
	s_u8FIRMTx2Buf[0] = FRAME_SOP; //0.头帧
  s_u8FIRMTx2Buf[1] = CMD_PRODATA_UP; //3.指令
	/*数据*/
	/*出水TDS值*/
	s_u8FIRMTx2Buf[2] = WIFITAG_OUTTDS;   //data.ID
	s_u8FIRMTx2Buf[3] = 4;                //data.type & data.len.h
	Duint_UartBuf.u32_data_val.uniDWord = (uint32_t)(g_TdsOut_Dis); //
	s_u8FIRMTx2Buf[4] = Duint_UartBuf.u32_data_val.uniByte[3];  //data.value.0
	s_u8FIRMTx2Buf[5] = Duint_UartBuf.u32_data_val.uniByte[2];  //data.value.1
	s_u8FIRMTx2Buf[6] = Duint_UartBuf.u32_data_val.uniByte[1];  //data.value.2
	s_u8FIRMTx2Buf[7] = Duint_UartBuf.u32_data_val.uniByte[0];  //data.value.3	
	/*数据长度+*/
	s_TxFirmLen += 6;		
	
	/*故障状态*/
	s_u8FIRMTx2Buf[8] = WIFITAG_ERRSTA;
	s_u8FIRMTx2Buf[9] = 4;
	if (g_Error_Flag & cf_Error3)
	{//漏水
		s_u8FIRMTx2Buf[10] = 2;
	}
	else if ((g_Error_Flag & cf_Error1) || F_WaterOverTime)
	{//超时	
		s_u8FIRMTx2Buf[10] = 43;
	}
	else if (g_Error_Flag & cf_Error2)
	{//频繁启停
		s_u8FIRMTx2Buf[10] = 46;
	}
	else if (g_Error_Flag & cf_Error6)
	{//低温故障
		s_u8FIRMTx2Buf[10] = 47;
	}
	else if(g_F_RX_Error)
	{//通讯故障
		s_u8FIRMTx2Buf[10] = 29;
	}	
	else
	{
		s_u8FIRMTx2Buf[10] = 0;
	}
	s_u8FIRMTx2Buf[11] = 0;
	s_u8FIRMTx2Buf[12] = 0;
	s_u8FIRMTx2Buf[13] = 0;	
	/*数据长度+*/
	s_TxFirmLen += 6;
	
	/*工作状态*/
	s_u8FIRMTx2Buf[14] = WIFITAG_WORKSTA;
	s_u8FIRMTx2Buf[15] = 4;
	if(F_WaterOverTime||(g_Error_Flag & cf_Error_Work) || g_F_RX_Error)
	{
		s_u8FIRMTx2Buf[16] = CURSTA_ERROR;
	}
	else
	{
		if(g_State_Work == C_WorkState_Water)
		{//制水
			s_u8FIRMTx2Buf[16] = CURSTA_WATER;
		}
		else
		{
			s_u8FIRMTx2Buf[16] = CURSTA_IDLE;
		}
  }
  s_u8FIRMTx2Buf[17] = 0;
	s_u8FIRMTx2Buf[18] = 0;
	s_u8FIRMTx2Buf[19] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;
  
  /*CF剩余寿命%*/
	s_u8FIRMTx2Buf[20] = WIFITAG_CFLIFE;
	s_u8FIRMTx2Buf[21] = 4;
  s_u8FIRMTx2Buf[22] = g_F1_Percent;
  s_u8FIRMTx2Buf[23] = 0;
	s_u8FIRMTx2Buf[24] = 0;
	s_u8FIRMTx2Buf[25] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;  	

  /*RO剩余寿命%*/
	s_u8FIRMTx2Buf[26] = WIFITAG_ROLIFE;
	s_u8FIRMTx2Buf[27] = 4;
  s_u8FIRMTx2Buf[28] = g_F2_Percent;
  s_u8FIRMTx2Buf[29] = 0;
	s_u8FIRMTx2Buf[30] = 0;
	s_u8FIRMTx2Buf[31] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;
	
	/*冲洗状态*/
	s_u8FIRMTx2Buf[32] = WIFITAG_FLASHSTA;
	s_u8FIRMTx2Buf[33] = 4;
	if(g_WifiFlash_Sta>1)
  s_u8FIRMTx2Buf[34] = g_WifiFlash_Sta;
	else
	s_u8FIRMTx2Buf[34] = 1;	
  s_u8FIRMTx2Buf[35] = 0;
	s_u8FIRMTx2Buf[36] = 0;
	s_u8FIRMTx2Buf[37] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;	

//	/*故障状态*/
//	s_u8FIRMTx2Buf[38] = WIFITAG_ERRSTA;
//	s_u8FIRMTx2Buf[39] = 4;
//  s_u8FIRMTx2Buf[40] = 0;
//  s_u8FIRMTx2Buf[41] = 0;
//	s_u8FIRMTx2Buf[42] = 0;
//	s_u8FIRMTx2Buf[43] = 0;
//	/*数据长度+*/
//	s_TxFirmLen += 6;

	/*RO滤芯更换提醒*/
	s_u8FIRMTx2Buf[38] = WIFITAG_ROWARN;
	s_u8FIRMTx2Buf[39] = 4;
  s_u8FIRMTx2Buf[40] = g_F2.state;
  s_u8FIRMTx2Buf[41] = 0;
	s_u8FIRMTx2Buf[42] = 0;
	s_u8FIRMTx2Buf[43] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;

	/*RO滤芯复位*/
	s_u8FIRMTx2Buf[44] = WIFITAG_RORESET;
	s_u8FIRMTx2Buf[45] = 4;
  if (g_WIFIAPI_f.bits.b_WifiF2RST_U)
	{//上报复位
		s_u8FIRMTx2Buf[46] = 0x01;
		g_WIFIAPI_f.bits.b_WifiF2RST_U = 0;
	}
  else
	{
		s_u8FIRMTx2Buf[46] = 0x00;
	}		
  s_u8FIRMTx2Buf[47] = 0;
	s_u8FIRMTx2Buf[48] = 0;
	s_u8FIRMTx2Buf[49] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;   

	/*一键冲洗*/
	s_u8FIRMTx2Buf[50] = WIFITAG_HANDCLR;
	s_u8FIRMTx2Buf[51] = 4;
	if(g_WIFIUse_flag.bits.b_keyclr_app_f == 0)
  s_u8FIRMTx2Buf[52] = 0;
	else if(g_WIFIUse_flag.bits.b_keyclr_app_f==1)
	s_u8FIRMTx2Buf[52] = 1;
  s_u8FIRMTx2Buf[53] = 0;
	s_u8FIRMTx2Buf[54] = 0;
	s_u8FIRMTx2Buf[55] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;	
	
	/*CF滤芯复位*/
	s_u8FIRMTx2Buf[56] = WIFITAG_CFRESET;
	s_u8FIRMTx2Buf[57] = 4;
  if (g_WIFIAPI_f.bits.b_WifiF1RST_U)
	{//上报复位
		s_u8FIRMTx2Buf[58] = 0x01;
		g_WIFIAPI_f.bits.b_WifiF1RST_U = 0;
	}	
	else
	{
		s_u8FIRMTx2Buf[58] = 0x00;
	}
  s_u8FIRMTx2Buf[59] = 0;
	s_u8FIRMTx2Buf[60] = 0;
	s_u8FIRMTx2Buf[61] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;
	
	/*CF滤芯更换提醒*/
	s_u8FIRMTx2Buf[62] = WIFITAG_CFWARN;
	s_u8FIRMTx2Buf[63] = 4;
  s_u8FIRMTx2Buf[64] = g_F1.state;
  s_u8FIRMTx2Buf[65] = 0;
	s_u8FIRMTx2Buf[66] = 0;
	s_u8FIRMTx2Buf[67] = 0;
	/*数据长度+*/
	s_TxFirmLen += 6;
	
	/*断水（超时）保护*/
	s_u8FIRMTx2Buf[68] = WIFITAG_WATBREAK;
	s_u8FIRMTx2Buf[69] = 1;
	if((g_KeyType&SHIELDPROTECT_OK)==SHIELDPROTECT_OK)
	s_u8FIRMTx2Buf[70] = 0;
	else
  s_u8FIRMTx2Buf[70] = 1;
	/*数据长度+*/
	s_TxFirmLen += 3;	

  /*简易鲜活水开关*/
	s_u8FIRMTx2Buf[71] = WIFITAG_NOUSESW;
	s_u8FIRMTx2Buf[72] = 1;
	if((g_KeyType&SHIELDNOUSERCLR_OK)==SHIELDNOUSERCLR_OK)
	s_u8FIRMTx2Buf[73] = 0;
	else
  s_u8FIRMTx2Buf[73] = 1;
	/*数据长度+*/
	s_TxFirmLen += 3;
	
  /*鲜活水开关*/
	s_u8FIRMTx2Buf[74] = WIFITAG_HOLYSW;
	s_u8FIRMTx2Buf[75] = 1;
	if((g_KeyType&SHIELDHOLYCLR_OK)==SHIELDHOLYCLR_OK)
	s_u8FIRMTx2Buf[76] = 0;
	else
  s_u8FIRMTx2Buf[76] = 1;
	/*数据长度+*/
	s_TxFirmLen += 3;
  	
	
	s_u8FIRMTx2Buf[s_TxFirmLen-2] = wifi_crc8(&s_u8FIRMTx2Buf[2],(s_TxFirmLen - FRAMFORMAT_LEN));//9.校验
	s_TX_Length = s_TxFirmLen;
	TxSwitchCode_DealFun(); //转码
	s_u8FIRMTx2Buf[s_TX_Length-1] = FRAME_EOP;//10.尾码
  Uart2_Send_EnFun();		
}

/*TxSwitchCode_DealFun 
*@description:发送数据换码处理函数，发送数据遇到FF，FE,FD换码
*@param:none      
*@param:none
*@return:返回校验值
*/
void TxSwitchCode_DealFun(void)
{
//	Int_UartBuff1.bytes.high = s_u8FIRMTx2Buf[1];
//	Int_UartBuff1.bytes.low = s_u8FIRMTx2Buf[2];
	s_wifibuf5 =s_TX_Length;
	s_u8Tx2Buf[0] = FRAME_SOP;
	s_wifibuf7 = 1;
  for (s_wifibuf6 = 1;s_wifibuf6< (s_wifibuf5 - 1);s_wifibuf6++)
	{
		switch(s_u8FIRMTx2Buf[s_wifibuf6])
		{
			case 0xC0:
				/*数据是0xFF*/
				s_u8Tx2Buf[s_wifibuf7++] = 0xDB;
				s_u8Tx2Buf[s_wifibuf7++] = 0xDC;
			  s_TX_Length++;
				break;
			case 0xDB:
				/*数据是0xFE*/
				s_u8Tx2Buf[s_wifibuf7++] = 0xDB;
				s_u8Tx2Buf[s_wifibuf7++] = 0xDD;
			   s_TX_Length++;
				break;
			case 0xD0:
				/*数据是0xFD*/
				s_u8Tx2Buf[s_wifibuf7++] = 0xDB;
				s_u8Tx2Buf[s_wifibuf7++] = 0xDE;
			  s_TX_Length++;
				break;
			default :
				s_u8Tx2Buf[s_wifibuf7++] = s_u8FIRMTx2Buf[s_wifibuf6];
				break;
		}
	}
  s_u8Tx2Buf[s_wifibuf7] = FRAME_EOP;		
}	

/*RxDecode_DealFun 
*@description:接收数据的转码处理，发送数据遇到FF，FE,FD换码
*@param:none      
*@param:none
*@return:返回校验值
*/
void RxDecode_DealFun(void)
{
	s_u8Rx2Buf[0] = FRAME_SOP;
	s_wifibuf7 = 1;
	for(s_wifibuf6 = 1;s_wifibuf6< (s_Rx2data_len - 1);s_wifibuf6++)
	{
		switch(s_u8FIRMRx2Buf[s_wifibuf6])
		{
			case 0xDB:
				/*数据是0xFF*/
        if (s_u8FIRMRx2Buf[s_wifibuf6 + 1] == 0xDC)
				{//下一个数据是0xFD
					s_wifibuf6++;       //有转码跳过一个数据
					s_u8Rx2Buf[s_wifibuf7++] = 0xC0;
				}
				else if(s_u8FIRMRx2Buf[s_wifibuf6 + 1] == 0xDD)
				{
					s_wifibuf6++;       //有转码跳过一个数据
					s_u8Rx2Buf[s_wifibuf7++] = 0xDB;
				}
				else if(s_u8FIRMRx2Buf[s_wifibuf6 + 1] == 0xDE)
				{
					s_wifibuf6++;       //有转码跳过一个数据
					s_u8Rx2Buf[s_wifibuf7++] = 0xD0;
				}
        else
				{//不需要转码的数据
					s_u8Rx2Buf[s_wifibuf7++] = s_u8FIRMRx2Buf[s_wifibuf6];
				}
				break;
			default :   //不需要转码的数据
				s_u8Rx2Buf[s_wifibuf7++] = s_u8FIRMRx2Buf[s_wifibuf6];
				break;
		}
	}
	s_Rx2Order = 0;
	s_Rx2data_len = 0;
	/*最后一帧*/
	s_u8Rx2Buf[s_wifibuf7] = FRAME_EOP;
	/*赋值解码后的接收数据长度*/
	s_RxFirmLen = s_wifibuf7 +1;
}

/*wifi_crc8 
*@description:校验码计算
*@param:none      
*@param:none
*@return:返回校验值
*/
uint8_t wifi_crc8(uint8_t *p,uint8_t counter)
{
    s_crc8_cksum = 0;

    for (; counter > 0; counter--) {
        s_crc8_cksum = CRC8_Table[s_crc8_cksum ^ *p]; //查表得到CRC码
        p++;
    }
    return s_crc8_cksum;
}

/*Uart2_Send_EN 
*@description:串口2发送数据使能
*@param:none      
*@param:none
*@return:返回校验值
*/
void Uart2_Send_EnFun(void)
{
	WIF_UART = s_u8Tx2Buf[0];
	s_Tx2Order = 1;
	WIF_UART_TXISR_EN;
}

/**
*@ Description:发送中断调用该函数
* @param req - none
* @param ind - none
* @return none
*/
void WIFI_TX_Isr_callback(void)
{
	  if(s_Tx2Order >= s_TX_Length)
		{
				WIF_UART_TXISR_DIS;				
		}
		else
		{
			WIF_UART = s_u8Tx2Buf[s_Tx2Order++];
		}	
}
/**
*@ Description:接收中断调用该函数
* @param req - none
* @param ind - none
* @return none
*/
void WIFI_RX_Isr_callback(uint8_t rx_data)
{	
    if(tail>=head||(tail<head  && tail< headre[cxcount]))
			ADDQ(RX_ISR_BUF,head,&tail,rx_data,L_RX_LENGTH);//只接收进队列 
		else
		{//防异常恢复
			head = tail;
			cxcount = 0;
			recount = 0;
			headre[cxcount] = head;
		}
}

