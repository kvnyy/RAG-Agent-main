//*****************************************************************************************************************	
//Copyright: chipsun 2020
//File name: filter_cal.h
//brief RO机滤芯寿命计算2级
//Author: 
//Version: V00
//Description:滤芯寿命计算

//Others:
//Log:20201113 初版
//*****************************************************************************************************************	
#ifndef FILTER_CAL_H
#define FILTER_CAL_H

//*****************************************************************************************************************	
#include <datatype.h>

/*define----------------------------------------------------*/
/*------水机规格型号定义------*/
//#define Model_CRN_YKP_1  (0X01<<5)  //带低压开关
//#define Model_CRN_YKP_2  (0X02<<5)  //流量用泵换算,寿命计算存储时间按天和10L
//#define Model_CRN_YKP_3  (0X03<<5)  //流量用泵换算

// Bit5-Bit0,共32个规格
//	#define		SPEC_600G  		(Model_CRN_YKP_2 | 0x00)	// 600G
//	#define		SPEC_500G 		(Model_CRN_YKP_2 | 0x01)	//
//	#define		SPEC_400G  		(Model_CRN_YKP_2 | 0x02)	//
//	#define		SPEC_100G 		(Model_CRN_YKP_2 | 0x03)	//
//	#define		SPEC_75G 			(Model_CRN_YKP_2 | 0x04)	//
//	#define		SPEC_50G  		(Model_CRN_YKP_2 | 0x05)	//
//  #define   SPEC_800G     (Model_CRN_YKP_2 | 0x06)  //

////*****************************************************************************************************************	
///*软件版本配置常量*/
//	#define		NO_WIfI			 (0x00<<7)				// Bit7:非WIFI
//	#define		WIFI			 	 (0x01<<7)				// Bit7:WIFI
//	#define		LEVEL_CLR		 (0x03<<5)				// Bit6Bit5:等级
//	#define		LEVEL_HIGH	 (0x02<<5)				// 高配
//	#define		LEVEL_MID		 (0x01<<5)				// 中配
//	#define		LEVEL_LOE		 (0x00<<5)				// 低配

//*编程选项*//
//  #define   C_MODEL		LEVEL_MID
//  #define   C_PRODUC_SPEC 	SPEC_800G
//	#define   C_SOFTWAREVERSION (NO_WIfI | C_MODEL | (0x1F & 0x02))  //软件版本
//*****************************************************************************************************************		
	/*机器码*/
//#if (C_PRODUC_SPEC == SPEC_400G)
//enum{
//	C_FILTER1_PLUS = (57),           //1L  换算公式1.05L/min,所以1L=1/(1.05/60)=1/1.05*60 = 57.14 
//  C_FILTER2_PLUS = (57),           //1L  换算公式1.05L/min,所以1L=1/(1.05/60)=1/1.05*60 = 57.14
//  C_FILTER3_PLUS = (57),

//	C_FILTER1_10L_PLUS = (571),       //10L  换算公式1.05L/min,所以10L=10/(1.05/60)=10/1.05*60 = 571.4 
//  C_FILTER2_10L_PLUS = (571),       //10L  换算公式1.05L/min,所以10L=10/(1.05/60)=10/1.05*60 = 571.4
//  C_FILTER3_10L_PLUS = (571),	
//	
//  C_F1_ACC_Flow_10L = (175),       //1.05L/min换算加速1000倍，1.05/60*1000 = 17.5
//  C_F2_ACC_Flow_10L = (175),       //1.05L/min换算加速1000倍，1.05/60*1000 = 17.5
//  C_F3_ACC_Flow_10L = (175),       //1.05L/min换算加速1000倍，1.05/60*1000 = 17.5
//	
//  C_F1TOTALLIFE_HOUR = (6*30*24),  //滤芯1总时间寿命
//  C_F2TOTALLIFE_HOUR = (24*30*24), //滤芯2总时间寿命
//  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
//	
//	C_F1TOTALLIFE_L = (2*1000),    //滤芯1总流量寿命
//	C_F2TOTALLIFE_L = (8*1000),	  //滤芯2总流量寿命
//	C_F3TOTALLIFE_L = (4*1000),   //滤芯3总流量寿命	
//};
//#elif (C_PRODUC_SPEC == SPEC_600G)
//enum{
//	C_FILTER1_PLUS = (38),           //1L  换算公式1.58L/min,所以1L=1/(1.58/60)=1/1.58*60 = 37.97
//  C_FILTER2_PLUS = (38),           //1L  换算公式1.58L/min,所以1L=1/(1.58/60)=1/1.58*60 = 37.97
//  C_FILTER3_PLUS = (38),

//	C_FILTER1_10L_PLUS = (380),       //10L  换算公式1.58L/min,所以10L=10/(1.58/60)=10/1.58*60 = 379.7 
//  C_FILTER2_10L_PLUS = (380),       //10L  换算公式1.58L/min,所以10L=10/(1.58/60)=10/1.58*60 = 379.7
//  C_FILTER3_10L_PLUS = (380),		

//  C_F1_ACC_Flow_10L = (263),       //1.58L/min换算加速1000倍，1.58/60*1000 = 26.3
//  C_F2_ACC_Flow_10L = (263),       //1.58L/min换算加速1000倍，1.58/60*1000 = 26.3
//  C_F3_ACC_Flow_10L = (263),       //1.58L/min换算加速1000倍，1.58/60*1000 = 26.3
//	
//  C_F1TOTALLIFE_HOUR = (6*30*24),  //滤芯1总时间寿命
//  C_F2TOTALLIFE_HOUR = (24*30*24), //滤芯2总时间寿命
//  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
//	
//	C_F1TOTALLIFE_L = (2400),    //滤芯1总流量寿命
//	C_F2TOTALLIFE_L = (8*1000),	  //滤芯2总流量寿命
//	C_F3TOTALLIFE_L = (4*1000),   //滤芯3总流量寿命
//};
//#elif (C_PRODUC_SPEC == SPEC_800G)
//enum{
//	C_FILTER1_PLUS = (28),           //1L  换算公式2.1L/min,所以1L=1/(2.1/60)=1/2.1*60 = 28.57
//  C_FILTER2_PLUS = (28),           //1L  换算公式2.1L/min,所以1L=1/(2.1/60)=1/2.1*60 = 28.57
//  C_FILTER3_PLUS = (28),

//	C_FILTER1_10L_PLUS = (286),       //10L  换算公式2.1L/min,所以10L=10/(2.1/60)=10/2.1*60 = 285.7 
//  C_FILTER2_10L_PLUS = (286),       //10L  换算公式2.1L/min,所以10L=10/(2.1/60)=10/2.1*60 = 285.7
//  C_FILTER3_10L_PLUS = (286),

//  C_F1_ACC_Flow_10L = (350),       //2.1L/min换算加速1000倍，2.1/60*1000 = 35
//  C_F2_ACC_Flow_10L = (350),       //2.1L/min换算加速1000倍，2.1/60*1000 = 35
//  C_F3_ACC_Flow_10L = (350),       //2.1L/min换算加速1000倍，2.1/60*1000 = 35
//	
//  C_F1TOTALLIFE_HOUR = (6*30*24),  //滤芯1总时间寿命
//  C_F2TOTALLIFE_HOUR = (24*30*24), //滤芯2总时间寿命
//  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
//	
//	C_F1TOTALLIFE_L = (3*1000),    //滤芯1总流量寿命
//	C_F2TOTALLIFE_L = (8*1000),	  //滤芯2总流量寿命
//	C_F3TOTALLIFE_L = (4*1000),   //滤芯3总流量寿命
//};
//#endif
/*时间常数*/
//#define C_FILTER_TIMEMIN  (15*24) //滤芯预警时间
//#define C_FILTER_FLOWMIN  (150) //滤芯预警流量值

/*软件规格版本*/
#define C_PRODUC_SPEC   	0x09    //大的版本
#define C_SOFTWAREVERSION   0x01    //小的版本
//#define C_SOFTWAREVERSION_2   0x02
//#define C_SOFTWAREVERSION_3  0x03

//#define C_SOFTWAREVERSION_5  0x05


#define C_FILTER_1H_HOUR  3600  //1小时等于3600S
#define C_FILTER_MAX_NUM 65530 //限制最大的数值
#define C_FILTER_ALLMAX_FLOW 10000000
#define C_FILTER_DAILY_LIMIT 10000
#define C_FILTER1_PLUS   60    //泵工作60S为1min
#define C_RAWFILTER_PULSE 60  //全部按1min存储
//#define C_RAWFILTER_PULSE 39//1L=1/(1.55/60)=1/1.55*60 = 38.7096
//#define C_RAWFILTER_PULSE_10L 390 //用于小数点的计算，且是用于进位的计算
//#define C_RAWFILTER_PULSE_POINT 3 //1.55L/MIN 中39-38.7096 = 0.2904 慢了 放大了10倍
#define C_FILTER2_PLUS   60    //泵工作60S为1min
#define C_FILTER2_500ML  30    //30s为500ml的纯水
#define C_FILTER3_PLUS   60    //泵工作60S为1min 
//#define C_FILTER_10MAX_NUM 650000 //限制最大的数值
//#define C_FLOW_PLUSE  1200  //1200个脉冲为1升

/*滤芯寿命状态*/
enum{
	C_FilterState_0 = 0,      //常规
	C_FilterState_1,          //预警
	C_FilterState_2           //报警
};

/*滤芯寿命*/
typedef struct
{
	uint16_t sec;             //秒
	uint16_t Liter;           //流量脉冲数
	uint16_t time_h;          //小时
	uint16_t flow;            //流量(在这里是泵工作的分钟时间)	
	uint8_t state;            //寿命状态		
}Filter_t;

//*****************************************************************************************************************	
/*显示板规格*/
//extern xdata CS_TwoByte_Type g_dis_spec; //显示板的规格型号
//extern xdata uint8_t g_dis_softver; //显示板的软件版本号
/*总的滤芯寿命预警的滤芯寿命*/
extern uint16_t  g_F1TotalLife_H; //滤芯1总时间寿命
extern uint16_t  g_F2TotalLife_H; //滤芯2总时间寿命
extern uint16_t  g_F1TotalLife_Flow; //滤芯1流量总寿命.泵时间，分钟存
extern uint16_t  g_F2TotalLife_Flow; //滤芯2流量总寿命.泵时间，分钟存
extern uint32_t g_F2_AllFlow_L;   //总的流量值
extern uint16_t g_F2_Daily_L;     //日饮用水量
extern uint32_t g_Watervoltotal_L;  //总的原水数量
extern uint16_t g_watervoldaily_L;  //日累计用水量
extern uint16_t g_purifiedtimetotal_T;//累计制水时间
extern uint16_t g_uptime_T; //累计运行时间
extern uint16_t g_usagecounttotal;//累计使用次数
extern uint8_t g_usagecountdaily;//日使用次数

extern uint16_t  g_F1min_H;       //滤芯1预警时间，总寿命的10%
extern uint16_t  g_F2min_H;       //滤芯2预警时间，总寿命的10%
extern uint16_t  g_F1min_flow;    //滤芯1流量预警，总寿命的10%
extern uint16_t  g_F2min_flow;    //滤芯2流量预警，总寿命的10%
extern uint8_t   g_F2_500ml;  //400G的流速是1L/MIN，一个塑料瓶的大小是500ml，所以是500/1000*60 = 30S
extern uint8_t   g_F2_500ML_MOD; //400G的流速是1L/MIN，是500ML的2倍 1000/500 = 2;
extern uint8_t   g_F2_1000ML_MOD;//由于纯水流量都是按1min存储一次的，为了同步，1.5L/min相当于1.5倍，再放大10倍 
extern uint8_t   g_FILTERRAW_MOD;  //由于原水流量都是按1min存储一次的，为了同步，1.5L/min相当于1.5倍，再放大10倍
/*滤芯寿命*/
extern Filter_t g_F1;    //滤芯CF
extern Filter_t g_F2;    //滤芯RO
extern uint8_t g_F1_Percent;  //滤芯1剩余寿命百分比
extern uint8_t g_F2_Percent;  //滤芯2剩余寿命百分比
extern uint8_t g_rawwater_pulse; //原水使用流量
extern uint16_t g_rawwater_pulse_point;//原水的流量脉冲计数小数部分
extern uint8_t g_savebottle_rem; //节省塑料瓶余数 
//extern xdata Filter_t g_F3;    //滤芯CB
/*寿命配置完成标志位*/
extern uint8_t g_f_lifecfg_ok;     //寿命配置OK，才能进行相关的寿命计算

/*extern function---------------------------------------------*/
void filterCal_mainloop(void);
#endif




