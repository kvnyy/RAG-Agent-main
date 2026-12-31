/*************************************************
Copyright: chipsun 2020
File name: api_canane_wifi_protocol.h
Author: 
Version: V00
Description:与

Others:
Log:20200611 初版
*************************************************/
#ifndef API_CANANE_WIFI_PROTOCOL_H
#define API_CANANE_WIFI_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

/*include------------------------------------------------------------*/
#include "drv_uart3.h"
#include "api_quen.h"
#include "datatype.h"

/*define-------------------------------------------------------------*/
/*串口发送配置*/
#define WIFICOM_TX_DATABUF  (UART3->BUF)       //发送缓存寄存器
#define WIFICOM_TX_ISR_EN   SET_BIT(UART3->CON2,UART_CON2_TXIEN)  //发送中断开启
#define WIFICOM_TX_ISR_DN   CLEAR_BIT(UART3->CON2,UART_CON2_TXIEN)  //发送中断关闭
#define WIFICOM_TX_IRFLAG_CLR() SET_BIT(UART3->STATE_CLR,UART_STATE_CLR_TXEMFCL) //清中断标志位
/**/
#define WIFIRCV_DATATEST_EN 0  //测试模式

#define WIFI_CLRDAILYDATA_T 0 //日使用数据的时间0-24
/*通讯数据*/
#define QUEN_DATABUF_NUM   4   //缓存4组数据

#define WIFI_RX_DATA_LEN   1 // 250
#define WIFI_TX_DATA_LEN   1 // 250

#define WIFI_TX_DECODE_LEN (1) // 200
#define WIFI_RX_DECODE_LEN (1) // 200

#define WIFI_RX_MINDATA_LEN  8 //接收的最短的数据长度

#define WIFI_UART_DISCONENCT_TIME  (180) //1s调用时机,3MIN
#define WIFI_DATA_SEND_CYCLE_TIME  (300) //1s时基，5MIN
#define WIFI_LOST_TIME 	   (300)             //1s时基，5min
#define WIFI_CNNFAIL_TIME  (300)        //1s时基，5min判断没有网络，或网络信号差，没有联网
#define WIFI_DATA_AQNETTIME_TIME   (1800) // 30min
#define WIFI_HEART_PK_TIME (30)          //1s时基，心跳包30S
#define WIFI_1SBASE_TIME   (100)         //        

#define WF_RESEND_TIME		   50	// 500MS之后重发数据
#define WF_SENDINVER_TIME    40  // 接收到帧之后间隔200MS延时发送?
#define WF_TXQUERY_CYCLE     33  //每5min发送一次全部数据

#define WF_UARTTxRESEND_NUM   3  //指令重发的次数3次
/*协议内容数据*/
/*头码.标识码*/
#define WF_FRAME_CODE 0XFE    //
/*转义码*/ 
#define WF_FRAMDATA_FD 0XFD   //
#define WF_FRAMDATA_FE 0XFE   //

#define WF_ACKCMD_BASE 0X80   //应答类+0x80

/*正常数据开头位置*/
#define WF_NFRAM_DATAST 6  //正常应答包的数据开始位置
#define WF_SERVFRAM_DATAST 16 //
#define WF_ACKMODEFRAM_DATAST 5 //应答的消息包开始的位置
#define WF_ACKSERVEFRAM_DATAST 14 //
//#define WF_SERVTYPE_HEADLEN 10 //服务的与MCU通讯的消息长度  

/*各种数据长度*/
#define WF_2GMIEI_LEN  15 
#define WF_2GIMSI_LEN  16
#define WF_2GMSG_LEN   47
#define WF_MODEHARDVER_LEN 5
#define WF_MODESOFTVER_LEN 5
#define WF_NODEICCID_LEN 20
#define WF_UNIMAC_LEN  8
#define WF_ERRCODE_LEN 5

/*配网模式*/
#define WF_PEIWANG_SOFTAP 0X01    //
#define WF_PEIWANG_SMARTLINK 0X02 //
#define WF_PEIWANG_AIRKISS 0X03   //
/*厂测*/
#define WF_MODEFAC_SART 0X01      //
#define WF_MODEFAC_FINISH 0X02    //
 
/*OTA升级*/
#define WF_MCUOTAUP_START 0X01    //
#define WF_MCUOTAUP_FINISH 0X02   //
#define WF_MODEOTAUP_START 0X03   //

/*联网状态*/
#define WF_CNNSTA_SOFTAPISOP 0X01     //是否开启softap 0：关 1：开启
#define WF_CNNSTA_STATIONISOP 0X02    //是否开启station 0：关 1：开启
#define WF_CNNSTA_SETMODEISOP 0X04    //是否开启配置模式 0：关闭 1：开启
#define WF_CNNSTA_LINKISCNN 0X08      //是否成功链接路由器 0：未连接 1：链接
#define WF_CNNSTA_CLOUNDISCNN 0X10    //是否成功链接云端 0：未连接 1：连接
#define WF_CNNSTA_ISINFACTEST 0X20    //是否处于厂测模式中 0：否 1：是
#define WF_CNNSTA_ISDYNREGISTER 0X40  //动态注册 0：未注册 1：已注册

#define WF_CNN_ONLINE 0x5A           //正常模式连接到云端
#define WF_TESTCNN_ONLINE 0x7A       //产测模式连接到云端
#define WF_TEST_MODE  0X20           //产测状态不做处理


/*应答属性*/
#define WF_PROP_VAL  0x30               //固定必须应答

/*自动息屏开关*/
#define WF_AUTOLED_OPEN 0X01            //自动息屏打开
#define WF_AUTOLED_CLOSE 0X00            //自动息屏打关

/*命令类别*/
typedef enum{
	WF_CMD_TYPE_NONE = 0,               
	WF_CMD_TYPE_MCUTOMODE,             
	WF_CMD_TYPE_MODETOMCU,             
	WF_CMD_TYPE_SERVTOMCU_T1,           
	WF_CMD_TYPE_CUSTOMTOMCU_T1,        
	WF_CMD_TYPE_MCUTOCUSTSERV_T2,       
	WF_CMD_TYPE_MCUTOCUSTSERV_T3,       
	WF_CMD_TYPE_MCUTOCUSTSERV_T4,	
	WF_CMD_TYPE_MCUTOCUSTSERV_T5,
  WF_CMD_TYPE_MCUTOTESTSERV,
  WF_CMD_TYPE_TESTSERVTOMCU,	
}WF_CMD_TYPE_T;

/*产品类型*/
typedef enum{
	WF_PROC_NONE = 0,
	WF_PROC_COMMERCIALWATERPUR,
	WF_PROC_COMMERCIALWATERSOFT,
	WF_PROC_XINYUE,
	WF_PROC_YUHE,
	WF_PROC_CANYINJI,
	WF_PROC_QIPAOJI,
	WF_PROC_FENZHIGONGSHUI,
	WF_PROC_RJYITIJI,
	WF_PROC_MEIYANSPAJI,
	WF_PROC_85HEVALVE,
}WF_PROC_SPEC_T;
/*应答类型*/
typedef enum{
	WF_ACK_NONE = 0,
	WF_ACK_DATAOK,
	WF_ACK_DATAERR,
	WF_ACK_ILLEGALCMD,
	WF_ACK_RESEND,
}WF_ACK_TYPE_T;

/*MCU到模块数据包消息数据类型*/
enum{
	MCUMOD_MSGTYPE_GETMODMSG = 0,     //0X00 获取模块信息
	MCUMOD_MSGTYPE_SETMODERESET,      //0x01 模块恢复出厂设置 
	MCUMOD_MSGTYPE_SETDISTTRIBUTENET,  //0x02 模块配网
	MCUMOD_MSGTYPE_SETMODEFACTEST,     //0x03 模块进入厂测
	MCUMOD_MSGTYPE_MCUUNIQUEID,       //0x04 MCU唯一码
  MCUMOD_MSGTYPE_GETWIFIMAC,	       //0x05 WiFi的MAC
  MCUMOD_MSGTYPE_GETWIFISSID,	       //0x06 路由器SSID
	MCUMOD_MSGTYPE_GET2GIMEI,         //0x07 2GIMEI
	MCUMOD_MSGTYPE_2GIMSI,             //0X08 2GIMSI
	MCUMOD_MSGTYPE_BSMSG,              //0X09 2G基站数据
	MCUMOD_MSGTYPE_OTAUP,              //0x0a MCU/模块升级  
	MCUMOD_MSGTYPE_MODEOTAURL,         //0x0b 模块 OTA URL
	MCUMOD_MSGTYPE_MCUOTAURL,	         //0X0C MCU OTA URL
  MCUMOD_MSGTYPE_PRODUCTKEY,         //0X0D PRODUCTKEY
	MCUMOD_MSGTYPE_GETMODESOFTVER,     //0X0E 模块软件版本
	MCUMOD_MSGTYPE_GETMODEHARDVER,     //0x0F 模块硬件版本
	MCUMOD_MSGTYPE_MCUSOFTVER,         //0x10 mcu软件版本
	MCUMOD_MSGTYPE_MCUHARDVER,  	     //0x11 mcu硬件版本
};
/*模块到MCU的数据包消息类型*/
enum{
	MODTMCU_MSGTYPE_NONE = 0,         //
	MODTMCU_MSGTYPE_CNNSTA,           //0X01  模块链接状态
	MODTMCU_MSGTYPE_MODMAC,           //0x02  模块MAC地址 
	MODTMCU_MSGTYPE_WIFISSID,         //0x03  wifiSSID
	MODTMCU_MSGTYPE_2GIMEI,           //0x04  模块IMEI
	MODTMCU_MSGTYPE_2GIMSI,           //0x05  模块IMSI
	MODTMCU_MSGTYPE_2GBSMSG,          //0X06  2G基站数据
	MODTMCU_MSGTYPE_MODERSSI,         //0x07  模块型号强度  
	MODTMCU_MSGTYPE_OTAUPMSG,         //0x08  OTA升级信息
	MODTMCU_MSGTYPE_GETMCUPK,         //0X09  MCU的PK	
	MODTMCU_MSGTYPE_MODESOFTVER,      //0X0A  模块软件版本
	MODTMCU_MSGTYPE_MODEHARDVER,      //0X0B  模块硬件版本
	MODTMCU_MSGTYPE_MCUTESTMSG,       //0X0C  MCU上报测试数据
	MODTMCU_MSGTYPE_MCUSOFTVER,       //0X0D  MCU软件版本
	MODTMCU_MSGTYPE_MODEICCID,        //0X0E  模块ICCID
};
/*MCU 与云平台数据包消息类型*/
enum{
	MUCSERVE_MSGTYPE_01GETPARA = 1,     //获取参数
	MCUSERVE_MSGTYPE_02CUSTOMSERVE,     //客户端数据
	MCUSERVE_MSGTYPE_03BUSINESSSERVE,   //业务服务器数据
	MCUSERVE_MSGTYPE_04APPLET,        //04数据,小程序显示数据
	MCUSERVE_MSGTYPE_05USRPARA,       //05用户设置上报参数
	MCUSERVE_MSGTYPE_06USROPT,        //06用户操作参数
  MCUSERVE_MSGTYPE_07SERVESET,      //服务设置参数
  MCUSERVE_MSGTYPE_08SHARESERVE,     //共享服务参数 
  MCUSERVE_MSGTYPE_09THIRDSERVE,    //第三方参数（平台下发）
  MCUSERVE_MSGTYPE_0AAUTHORIZESERVE,    //授权参数（平台下发）
  MCUSERVE_MSGTYPE_0BNETTIMESERVE,    //网络时间参数（平台下发）
  MCUSERVE_MSGTYPE_0CPOSITIONSERVE,    //网络时间参数（平台下发）  	
};

/*与平台的数据包类型中的数据ID*/
/*01包数据ID*/
enum{
	MCUSERVE_01PACKT_ID_SET = 0X01,  //功能定义  
	MCUSERVE_01PACKT_ID_INTERVAL,    //设置获取设备显示频率
};

enum{
	CUSERVE_01PACKT_GETNETTIME = 0X01,
	CUSERVE_01PACKT_GETAUTHORIZE = 0X02,
	CUSERVE_01PACKT_GETMACHINEPARAM = 0X03,
	CUSERVE_01PACKT_GETUSRSETPARAM = 0X04,
	CUSERVE_01PACKT_GETUSROPTPARAM = 0X05,
	CUSERVE_01PACKT_GETSERVSETPARAM = 0X06,
	CUSERVE_01PACKT_GETSHAREPARAM = 0X07,
	CUSERVE_01PACKT_GETTHIRDPARAM = 0X08,
};

/*02包数据ID*/
enum{
	MCUSERVE_02PK_ID_DATE = 0X01, //日期
	MCUSERVE_02PK_ID_MODEL,      //型号
	MCUSERVE_02PK_ID_MCUSV,      //主板软件版本
	MCUSERVE_02PK_ID_MCUHV,      //主板硬件版本
	MCUSERVE_02PK_ID_MODESV,     //模块软件版本
	MCUSERVE_02PK_ID_MODEHV,     //模块硬件版本 
	MCUSERVE_02PK_ID_WIFIMAC,     //WIFI模块的MAC
	MCUSERVE_02PK_ID_ROUTERSSID,  //路由器SSID
	MCUSERVE_02PK_ID_2GIMEI,  //2G模块IMEI
	MCUSERVE_02PK_ID_2GIMSI,  //2G模块IMSI
	MCUSERVE_02PK_ID_2GMNG,  //2G模块MNG
	MCUSERVE_02PK_ID_2GMCC,  //2G模块MCC
	MCUSERVE_02PK_ID_2GBSNUM,  //2G基站数量
	MCUSERVE_02PK_ID_2GBS01,  //2G基站01数据
	MCUSERVE_02PK_ID_2GBS02,  //2G基站02数据	
	MCUSERVE_02PK_ID_2GBS03,  //2G基站03数据	
	MCUSERVE_02PK_ID_2GBS04,  //2G基站04数据
	MCUSERVE_02PK_ID_2GBS05,  //2G基站05数据
	MCUSERVE_02PK_ID_2GBS06,  //2G基站06数据
	MCUSERVE_02PK_ID_MODOTAURL,  //模组OTA URL
	MCUSERVE_02PK_ID_MCUOTAURL,  //MCU OTA URL	
};

/*04包数据ID*/
enum{
	MCUSERVE_04PK_ID_DATE = 0x01,  //日期时间
    MCUSERVE_04PK_ID_PPLIFE = 0X02, //PP滤芯百分比
    MCUSERVE_04PK_ID_CBLIFE = 0X03,	//
    MCUSERVE_04PK_ID_ROLIFE = 0X04, //RO滤芯百分比
    MCUSERVE_04PK_ID_TDSOUT = 0X07, //净水TDS
    MCUSERVE_04PK_ID_TDSIN = 0X08, //原水TDS
    MCUSERVE_04PK_ID_WATERINTEMP = 0X0D, //原水进水温度 	
    MCUSERVE_04PK_ID_DRINKVOLDAILY = 0X0F,   //日饮水量 (纯水)
    MCUSERVE_04PK_ID_PURIFIEDVOLTOTAL = 0X10, //总净水量（总制水）
	MCUSERVE_04PK_ID_WATERVOLDAILY = 0X15, //日累计用水量
	MCUSERVE_04PK_ID_WATERVOLTOTAL = 0X16, //总累计用水量
	MCUSERVE_04PK_ID_PURIFIEDTIMETOTAL = 0X17, //累计制水时间
	MCUSERVE_04PK_ID_UPTIME = 0X18,  //累计运行时间
	MCUSERVE_04PK_ID_USAGECOUNTTOTAL = 0X19, //累计使用次数
	MCUSERVE_04PK_ID_USAGECOUNTDAILY = 0X1A, //日使用次数
    MCUSERVE_04PK_ID_ERRCODE = 0X38,	//故障
	MCUSERVE_04PK_ID_SAVEBOTTLENUM = 0X4C, //节约塑料瓶
};

/*05包数据ID*/
enum{
	MCUSERVE_05PK_ID_DATE = 0x01,
	MCUSERVE_05PK_ID_FLITERRST = 0X2B,
};

/*06包数据ID*/
enum{
	MCUSERVE_06PK_ID_DATE = 0x01,
	MCUSERVE_06PK_ID_STERIGERBTN = 0X05, //杀菌开关用作自动息屏屏蔽开关
	MCUSERVE_06PK_ID_HANDCLR = 0X0A,     //强制冲洗
	MCUSERVE_06PK_ID_FLGOODSWARN = 0X0C, //串货报警
};

/*07包数据ID*/
enum{
	MCUSERVE_07PK_ID_DATE = 0x01,
	
};

/*故障*/
enum{
	WF_ERR1_NC = 0X01,
	WF_ERR1_HALL = 0X02,
	WF_ERR1_NO_WATER = 0X04,
	WF_ERR1_FLOWMETER = 0X08,
	WF_ERR1_OUT_WATER = 0X10,
	WF_ERR1_HEAT = 0X20,
	WF_ERR1_MOTOR = 0X40,	
	WF_ERR1_WATERLEAKAGE = 0X80,
};

enum{
	WF_ERR2_SALTLACK = 0X01,
	WF_ERR2_NTC = 0X02,
	WF_ERR2_TDS = 0X04,
	WF_ERR2_TOC = 0X08,
	WF_ERR2_WATERLACK = 0X10,
//	WF_ERR2_HEAT = 0X20,
//	WF_ERR2_MOTOR = 0X40,	
//	WF_ERR2_WATERLEAKAGE = 0X80,
};

/*发送通讯*/
/*应答*/
enum{
	MCU_PKACK_INDEX = 0,
	MCU_SFVERACK_INDEX,
	MCU_HDVERACK_INDEX,
	MCU_MODDATAACK_INDEX,
	MCU_SERVATAACK_INDEX,
    MCU_PACK6_INDEX,	
	MCU_ACKINDEX_ARRY_LEN,
};

/*发送的配置参数*/
enum{
	WF_TXPERIODUP = 0,   //循环数据
	WF_MCUMOD_ACK,       //应答模块
	WF_MCUSERV_ACK,      //应答平台
	WF_MCUPK_ACK,        //回复PK值
	WF_MCUSFVER_ACK,     //回复软件版本 
	WF_MCUHDVER_ACK,     //回复硬件版本
 	WF_MCUERRCODE_UP,    //上报故障数据 
    WF_MCUCHKMODMSG_UP,  //查询模块硬件信息，作为心跳包 
	WF_MCUP1DATA_UP,     //上报包1数据
	WF_MCUP2DATA_UP,     //上报包2数据
	WF_MCUP4DATA_UP,     //上报包4数据
	WF_MCUP5DATA_UP,     //上报包5数据 
	WF_MCUP6DATA_UP,     //上报包6数据  
	WF_MCUP7DATA_UP,     //上报包7数据
	WF_MCUPDATA_TEST,    //上报测试的数据
	WF_MCUWIFICFG_ASK,   //请求4G模块进入配网模式
	WF_TXWAITT,          //发送等待重发
	WF_TXINVAL,          //接收之后间隔发送  
};

/*数据处理结构*/
/*---------------------------**
**   8位变量位映射(位域)     **
**---------------------------**/
typedef union
{
	uint8_t byte;
	struct
	{
		uint8_t b0:1;
		uint8_t b1:1;
		uint8_t b2:1;
		uint8_t b3:1;
		uint8_t b4:1;
		uint8_t b5:1;
		uint8_t b6:1;
		uint8_t b7:1;
	} bits;
} WF_8Bit_Type;

/*---------------------------**
**    2字节的高/低字节映射   **
**---------------------------**/
typedef union
{
	uint16_t uniWord;
	uint8_t uniByte[2];
	struct
	{
		uint8_t high;
		uint8_t low;
	} bytes;
} WF_TwoByte_Type;

/*---------------------------**
**     4字节的相应字节映射   **
**---------------------------**/
typedef union
{
	uint32_t uniDWord;
	uint16_t uniWord[2];
	uint8_t uniByte[4];
} WF_FourByte_Type;


/*属性*/
typedef union{
	uint8_t wf_property_val;      //属性值
	struct{
		uint8_t b_priority : 4;   //优先级
		uint8_t b_req_ack : 2;    //请求应答
		uint8_t b_reserve : 2;    //预留
	}bits;
}WF_PROP_VAL_T;

/*网络时间结构*/
typedef union {
	struct{
		uint8_t year;
		uint8_t month;
		uint8_t day;
		uint8_t hour;
		uint8_t minute;
		uint8_t second;
	}net_time_info;
  uint8_t timedata_buf[6];
}WF_DATETIME_T;

#pragma pack(1)
/*各个基站的数据*/
typedef struct{
  WF_TwoByte_Type bs_lac_id;
	WF_FourByte_Type bs_cell_id;
	uint8_t bs_rssi;
}WF_BSDATA_T;

/*基站总数据*/
typedef struct{
	WF_TwoByte_Type wf_2gmnc;
	WF_TwoByte_Type wf_2gmcc;
	uint8_t wf_2gbsnum;
	WF_BSDATA_T wf_bs1_data;
	WF_BSDATA_T wf_bs2_data;
	WF_BSDATA_T wf_bs3_data;
	WF_BSDATA_T wf_bs4_data;
	WF_BSDATA_T wf_bs5_data;
	WF_BSDATA_T wf_bs6_data;	
}WF_2GBS_MSG_T;

/*包头*/
typedef struct{
	uint8_t wf_frame_startcode;   //头码
	uint16_t wf_frame_len;        //长度
	uint8_t wf_frame_packindex;   //包指令
	WF_PROP_VAL_T wf_frame_prop;  //属性
	WF_CMD_TYPE_T wf_frame_cmd;   //指令
}WF_NORMALFRAM_HEAD_T;

typedef struct{
	uint8_t wf_frame_startcode;   //头码
	uint16_t wf_frame_len;        //长度
	uint8_t wf_frame_packindex;   //包指令
  uint8_t wf_ackfram_cmd;       //应答包指令类别	
}WF_ACKFRAM_HEAD_T;

/*数据包格式*/
/*MCU与模块的通讯*/
typedef struct{
	uint8_t data_msgtype;
	uint8_t data_len;
	uint8_t *data_buf;
}WF_DATA_PACK_T;
/*MCU与平台消息报*/
typedef struct{
	uint8_t unique_id[8];
	uint8_t product_spec;
	uint8_t data_type;
}MCUSERVE_DATA_PACK_T;
/*MCU与平台应答包*/
typedef struct{
	uint8_t unique_id[8];
	uint8_t product_spec;
	WF_ACK_TYPE_T WF_ack_type;
}MCUSERVE_ACKDATA_PACK_T;

/*正常通讯格式*/
typedef struct{
	WF_NORMALFRAM_HEAD_T *wf_fram_head;
	uint8_t *databuf;
	uint8_t wf_fram_checksusum;
	uint8_t wf_fram_endcode;
}WIFI_NORMAL_FRAME_T;

///*通讯格式MCU与模块*/
//typedef struct{
//	WF_NORMALFRAM_HEAD_T wf_fram_head;
//  WF_DATA_PACK_T *data_pack_buf;    //包数据
//  uint8_t wf_frame_chksum;          //校验码 
// 	uint8_t wf_frame_endcode; 	      //尾码
//}WIFI_DATAFRAME_T;

///*通讯格式MCU与平台*/
//typedef struct{
//	WF_NORMALFRAM_HEAD_T wf_fram_head;
//  MCUSERVE_DATA_PACK_T *data_pack_buf;//包数据
//  uint8_t wf_frame_chksum;          //校验码 
// 	uint8_t wf_frame_endcode; 	      //尾码	
//}WIFI_MSGFRAME_T;

/*MCU的应答格式*/
typedef struct{
	WF_ACKFRAM_HEAD_T *wf_fram_head;
	uint8_t *data_buf;
	uint8_t wf_frame_chksum;          //校验码 
 	uint8_t wf_frame_endcode; 	      //尾码	
}WIFI_ACKFRAME_T;

///*MCU与模块的应答格式*/
//typedef struct{
//	WF_ACKFRAM_HEAD_T wf_fram_head; 
//  WF_ACK_TYPE_T wf_ack_type;        //应答类型
//  uint8_t wf_frame_chksum;          //校验码 
// 	uint8_t wf_frame_endcode; 	      //尾码	
//}WIFI_MCUMODELACK_FRAM_T;

///*CMU与平台应答*/
//typedef struct{
//	WF_ACKFRAM_HEAD_T wf_fram_head;  // 
//	MCUSERVE_ACKDATA_PACK_T wf_mcuserv_ackdata; //
//  uint8_t wf_frame_chksum;          //校验码 
// 	uint8_t wf_frame_endcode; 	      //尾码	
//}WIFI_MCUSERVE_FRAM_T;

#pragma pack()

/*复位标志位*/
typedef union{
	uint8_t bytes;
	struct{
		uint8_t b_pp_reset : 1;   //pp滤芯复位
		uint8_t b_f2_reset : 1;   //预留滤芯寿命2复位
		uint8_t b_ro_reset : 1;   //ro滤芯复位	
		uint8_t b_f4_reset : 1;   //预留滤芯寿命4复位
		uint8_t b_f5_reset : 1;   //预留滤芯寿命5复位
		uint8_t b_f6_reset : 1;   //预留滤芯寿命6复位
		uint8_t b_f7_reset : 1;   //预留滤芯寿命7复位
		uint8_t b_f8_reset : 1;   //预留滤芯寿命8复位		
	}bits;
}WIFI_REST_STA_T;

/*YMODE ota 消息*/
typedef struct{
	uint8_t ymode_otaup_msg;
}YMD_OTA_MSG_T;

/*通讯处理数据*/
typedef struct{
	uint16_t comm_rx_cnt;
	uint16_t comm_tx_cnt;
	uint16_t com_tx_length;
	uint16_t com_rx_length;
	uint8_t *tx_databuf;
	uint8_t *rx_databuf;
}WIFI_COMM_INFO_T;

typedef union{
	uint8_t flag_byte;
	struct{
		uint8_t b_firstcode_ok : 1;
		uint8_t b_2G_info_getok : 1;	// 2G模块信息获取成功 [IEMI] [IMSI] [硬件版本] [软件版本]
		uint8_t b_06pk_handclren : 1;
		uint8_t b_06pk_flgoodswarn : 1;	
		uint8_t b_06pk_up_en : 1;
		uint8_t b_02pk_up_en : 1;
		uint8_t b_wfcnn_ok : 1;  		
		uint8_t b_wfgetnettime_ok : 1;
	}bits;
}WIFI_USER_FLAG_T;

typedef union{
	uint8_t flag_byte;
	struct{
		uint8_t b_06pk_autodisleden : 1;
		uint8_t b_wf_infactorymode : 1;   //处于产测模式
		uint8_t b_wf_reset : 1;  		  //wifi模块复位, 进入配网模式
		uint8_t b_reserve_5 : 5;
	}bits;
}WIFI_USER_FLAG_EXE_T;
/*WiFi应答指令缓存*/
typedef union{
	uint8_t bytes;
	struct{
		uint8_t b_mcumod_ack : 1; //bit0  应答模块发的数据
		uint8_t b_mcuserv_ack : 1; //bit1 应答服务平台发的数据
		uint8_t b_mcupk_ack : 1;   //bit2 应答发送PK值
		uint8_t b_mcusfver_ack : 1; //bit3	应答发送MCU软件版本
		uint8_t b_mcuhdver_ack : 1; //bit4	应答发送MCU硬件版本
		uint8_t b_mcurcv_test  : 1; //bit5  用于测试接收的数据对不对
		uint8_t b_mcuwifcfg_ask : 1;//bit6  用于4G模块进入配网模式，强制退出模块的厂测模式
		uint8_t b_mcu_reserv_ack : 1;//bit7	预留 		
	}bits;
}WF_ACKCMDL_T;

typedef union{
	uint8_t bytes;
	struct{
		uint8_t b_mcuerrcode_up : 1;  //bit0  上报故障代码
		uint8_t b_mcup1data_up : 1;   //bit1  上报数据包1
		uint8_t b_mcup2data_up : 1;   //bit2  上报数据包2
		uint8_t b_mcup4data_up : 1;   //bit3  上报数据包4
		uint8_t b_mcup5data_up : 1;   //bit4  上报数据包5
		uint8_t b_mcup6data_up : 1;	  //bit5  上报数据包6
		uint8_t b_mcup7data_up : 1;   //bit6  上报数据包7
		uint8_t b_mcuchkmodmsg_up : 1; //bit7 MCU查询模块硬件信息				
	}bits;
}WF_MCUUPDATAL_T;

/*const--------------------------------------------------------------*/


/*globle variable----------------------------------------------------*/
extern uint8_t g_pack_rxindex_arry[MCU_ACKINDEX_ARRY_LEN]; //
extern WF_NORMALFRAM_HEAD_T g_pack_rxhead_arry[MCU_ACKINDEX_ARRY_LEN];
extern uint8_t g_pack_txindex_arry[WF_CMD_TYPE_TESTSERVTOMCU]; //
extern uint16_t g_headre_buf[QUEN_DATABUF_NUM]; //存储接收的首位置
extern uint16_t g_tailre_buf[QUEN_DATABUF_NUM]; //存储接收的结束位置
extern uint8_t g_wifi_txdata_buf[WIFI_TX_DATA_LEN];//
extern uint8_t g_wifi_rxdata_buf[WIFI_RX_DATA_LEN];// 
extern uint8_t g_wifi_rxdecode_buf[WIFI_RX_DECODE_LEN]; //
extern uint8_t g_wifi_txdecode_buf[WIFI_TX_DECODE_LEN]; // 
extern uint8_t g_quen_databuf_cnt;  //
extern uint8_t g_quen_dealdata_cnt; //
extern uint16_t g_wifi_txdecode_len;//
extern uint16_t g_wifi_rxdecode_len;  //
extern WIFI_COMM_INFO_T g_wifi_com_info;//
extern WIFI_USER_FLAG_T g_wifi_usr_falg;//
extern WIFI_USER_FLAG_EXE_T g_wifi_usr_extfalg;
/**/
extern uint16_t g_wifi_cnnfail_t;  //联网失败时间计时
/*协议变量*/
extern WIFI_NORMAL_FRAME_T g_normalfram_info; 
extern WIFI_ACKFRAME_T g_ackfram_info;
extern WF_TwoByte_Type g_wfmode_cnnsta;
extern WIFI_REST_STA_T g_wifi_resetcmd;     //
extern WF_DATETIME_T g_wf_nettime_info;     //
//extern uint8_t g_wifi_clrcmd;             //
extern uint8_t g_wifi_clrsta;               //
extern uint8_t g_wifi_flgoods_warn;         //
extern uint8_t g_wifi_autodisled;           //
extern uint8_t g_wifi_pk1setparam_val;      //数据包1设置参数的命令值
extern uint8_t g_2gimei[WF_2GMIEI_LEN];     //
extern uint8_t g_2gimsi[WF_2GIMSI_LEN];     //
extern uint8_t g_unimac[WF_UNIMAC_LEN];     //
extern uint8_t g_wf_errcode[WF_ERRCODE_LEN]; //
extern WF_2GBS_MSG_T g_2gmsg;
extern uint8_t WF_2G_RSSI;
extern uint8_t WF_2G_otacmd;
extern uint8_t WF_modehardver[WF_MODEHARDVER_LEN];
extern uint8_t WF_modesofver[WF_MODESOFTVER_LEN];
extern uint8_t WF_modeiccid[WF_NODEICCID_LEN];

/*发送*/
extern WF_ACKCMDL_T g_wf_ackcmd_L;
extern WF_MCUUPDATAL_T g_wf_dataup_L;

/*OTA*/
extern YMD_OTA_MSG_T g_otaup_msg;
/*extern function----------------------------------------------------*/
extern void wifi_ram_init(void);
extern void wifi_sendcycle_deal(void);
extern void wifi_send_handle(void);
extern void wifi_receive_handle(void);
extern void wifi_disconnect_delay(void);
extern void wifi_tx_isr_callback(void);
extern void wifi_rx_isr_callback(uint8_t rx_data);

/*-------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif

