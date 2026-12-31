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
#include <dataconfig.h>
#include <datatype.h>

/*define----------------------------------------------------*/
/*------水机规格型号定义------*/
#define Model_CRN_5270jdjz_1  (0X01<<5)  //双把手直驱龙头
#define Model_CRN_5270jdjz_2  (0X02<<5)  //7字型龙头
//#define Model_CRN_YKP_2  (0X02<<5)  //流量用泵换算,寿命计算存储时间按天和10L
//#define Model_CRN_YKP_3  (0X03<<5)  //流量用泵换算

// Bit5-Bit0,共32个规格
	#define		SPEC_600G  		(Model_CRN_5270jdjz_2 | 0x00)	// 600G
	#define		SPEC_500G 		(Model_CRN_5270jdjz_2 | 0x01)	//
	#define		SPEC_400G  		(Model_CRN_5270jdjz_2 | 0x02)	//
	#define		SPEC_100G 		(Model_CRN_5270jdjz_2 | 0x03)	//
	#define		SPEC_1000G 		(Model_CRN_5270jdjz_2 | 0x04)	//
	#define		SPEC_1200G  	(Model_CRN_5270jdjz_2 | 0x05)	//
  #define   SPEC_800G     (Model_CRN_5270jdjz_2 | 0x06) //

////*****************************************************************************************************************	
///*软件版本配置常量*/
	#define		NO_WIfI			 (0x00<<7)				// Bit7:非WIFI
	#define		WIFI			 	 (0x01<<7)				// Bit7:WIFI
	#define		LEVEL_CLR		 (0x03<<5)				// Bit6Bit5:等级
	#define		LEVEL_HIGH	 (0x02<<5)				// 高配
	#define		LEVEL_MID		 (0x01<<5)				// 中配
	#define		LEVEL_LOE		 (0x00<<5)				// 低配

//*编程选项*//
  #define   C_MODEL		LEVEL_HIGH
  #define   C_PRODUC_SPEC 	SPEC_1200G
	#define   C_SOFTWAREVERSION (NO_WIfI | C_MODEL | (0x1F & 0x03))  //软件版本
//*****************************************************************************************************************		
	/*机器码*/
#if (C_PRODUC_SPEC == SPEC_400G)
enum{
	C_FILTER1_PLUS = (57),           //1L  换算公式1.05L/min,所以1L=1/(1.05/60)=1/1.05*60 = 57.14 
  C_FILTER2_PLUS = (57),           //1L  换算公式1.05L/min,所以1L=1/(1.05/60)=1/1.05*60 = 57.14
  C_FILTER3_PLUS = (57),

	C_FILTER1_10L_PLUS = (571),       //10L  换算公式1.05L/min,所以10L=10/(1.05/60)=10/1.05*60 = 571.4 
  C_FILTER2_10L_PLUS = (571),       //10L  换算公式1.05L/min,所以10L=10/(1.05/60)=10/1.05*60 = 571.4
  C_FILTER3_10L_PLUS = (571),	
	
  C_F1_ACC_Flow_10L = (175),       //1.05L/min换算加速1000倍，1.05/60*1000 = 17.5
  C_F2_ACC_Flow_10L = (175),       //1.05L/min换算加速1000倍，1.05/60*1000 = 17.5
  C_F3_ACC_Flow_10L = (175),       //1.05L/min换算加速1000倍，1.05/60*1000 = 17.5
	
  C_F1TOTALLIFE_HOUR = (6*30*24),  //滤芯1总时间寿命
  C_F2TOTALLIFE_HOUR = (24*30*24), //滤芯2总时间寿命
  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
	
	C_F1TOTALLIFE_L = (2*1000),    //滤芯1总流量寿命
	C_F2TOTALLIFE_L = (8*1000),	  //滤芯2总流量寿命
	C_F3TOTALLIFE_L = (4*1000),   //滤芯3总流量寿命	
};
#elif (C_PRODUC_SPEC == SPEC_600G)
enum{
	C_FILTER1_PLUS = (38),           //1L  换算公式1.58L/min,所以1L=1/(1.58/60)=1/1.58*60 = 37.97
  C_FILTER2_PLUS = (38),           //1L  换算公式1.58L/min,所以1L=1/(1.58/60)=1/1.58*60 = 37.97
  C_FILTER3_PLUS = (38),

	C_FILTER1_10L_PLUS = (380),       //10L  换算公式1.58L/min,所以10L=10/(1.58/60)=10/1.58*60 = 379.7 
  C_FILTER2_10L_PLUS = (380),       //10L  换算公式1.58L/min,所以10L=10/(1.58/60)=10/1.58*60 = 379.7
  C_FILTER3_10L_PLUS = (380),		

  C_F1_ACC_Flow_10L = (263),       //1.58L/min换算加速1000倍，1.58/60*1000 = 26.3
  C_F2_ACC_Flow_10L = (263),       //1.58L/min换算加速1000倍，1.58/60*1000 = 26.3
  C_F3_ACC_Flow_10L = (263),       //1.58L/min换算加速1000倍，1.58/60*1000 = 26.3
	
  C_F1TOTALLIFE_HOUR = (6*30*24),  //滤芯1总时间寿命
  C_F2TOTALLIFE_HOUR = (24*30*24), //滤芯2总时间寿命
  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
	
	C_F1TOTALLIFE_L = (2400),    //滤芯1总流量寿命
	C_F2TOTALLIFE_L = (8*1000),	  //滤芯2总流量寿命
	C_F3TOTALLIFE_L = (4*1000),   //滤芯3总流量寿命
};
#elif (C_PRODUC_SPEC == SPEC_800G)
enum{
	C_FILTER1_PLUS = (28),           //1L  换算公式2.1L/min,所以1L=1/(2.1/60)=1/2.1*60 = 28.57
  C_FILTER2_PLUS = (28),           //1L  换算公式2.1L/min,所以1L=1/(2.1/60)=1/2.1*60 = 28.57
  C_FILTER3_PLUS = (28),

	C_FILTER1_10L_PLUS = (286),       //10L  换算公式2.1L/min,所以10L=10/(2.1/60)=10/2.1*60 = 285.7 
  C_FILTER2_10L_PLUS = (286),       //10L  换算公式2.1L/min,所以10L=10/(2.1/60)=10/2.1*60 = 285.7
  C_FILTER3_10L_PLUS = (286),

  C_F1_ACC_Flow_10L = (350),       //2.1L/min换算加速1000倍，2.1/60*1000 = 35
  C_F2_ACC_Flow_10L = (350),       //2.1L/min换算加速1000倍，2.1/60*1000 = 35
  C_F3_ACC_Flow_10L = (350),       //2.1L/min换算加速1000倍，2.1/60*1000 = 35
	
  C_F1TOTALLIFE_HOUR = (6*30*24),  //滤芯1总时间寿命
  C_F2TOTALLIFE_HOUR = (24*30*24), //滤芯2总时间寿命
  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
	
	C_F1TOTALLIFE_L = (3*1000),    //滤芯1总流量寿命
	C_F2TOTALLIFE_L = (11*1000),	 //滤芯2总流量寿命
	C_F3TOTALLIFE_L = (4*1000),   //滤芯3总流量寿命
};
#elif (C_PRODUC_SPEC == SPEC_1000G)
enum{
	C_FILTER1_PLUS = (23),           //1L  换算公式2.62L/min,所以1L=1/(2.62/60)=1/2.62*60 = 22.90
  C_FILTER2_PLUS = (23),           //1L  换算公式2.62L/min,所以1L=1/(2.62/60)=1/2.62*60 = 22.90
  C_FILTER3_PLUS = (23),

	C_FILTER1_10L_PLUS = (229),       //10L  换算公式2.62L/min,所以10L=10/(2.62/60)=10/2.62*60 = 229.0 
  C_FILTER2_10L_PLUS = (229),       //10L  换算公式2.62L/min,所以10L=10/(2.62/60)=10/2.62*60 = 229.0
  C_FILTER3_10L_PLUS = (229),

  C_F1_ACC_Flow_10L = (437),       //2.62L/min换算加速1000倍，2.62/60*1000 = 43.66666
  C_F2_ACC_Flow_10L = (437),       //2.62L/min换算加速1000倍，2.62/60*1000 = 43.66666
  C_F3_ACC_Flow_10L = (437),       //2.62L/min换算加速1000倍，2.62/60*1000 = 43.66666
	
  C_F1TOTALLIFE_HOUR = (12*30*24),  //滤芯1总时间寿命
  C_F2TOTALLIFE_HOUR = (36*30*24), //滤芯2总时间寿命
  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
	
	C_F1TOTALLIFE_L = (8*1000),    //滤芯1总流量寿命.原水计算
	C_F2TOTALLIFE_L = (11*1000),	 //滤芯2总流量寿命
	C_F3TOTALLIFE_L = (4*1000),    //滤芯3总流量寿命
	
};
	/*wifi配置信息*/
#define	C_wifi_model  2402       //WiFi配置信息

#elif (C_PRODUC_SPEC == SPEC_1200G)
enum{
	C_FILTER1_PLUS = (23),           //1L  换算公式2.62L/min,所以1L=1/(2.62/60)=1/2.62*60 = 22.90
  C_FILTER2_PLUS = (23),           //1L  换算公式2.62L/min,所以1L=1/(2.62/60)=1/2.62*60 = 22.90
  C_FILTER3_PLUS = (23),

	C_FILTER1_10L_PLUS = (229),       //10L  换算公式2.62L/min,所以10L=10/(2.62/60)=10/2.62*60 = 229.0 
  C_FILTER2_10L_PLUS = (229),       //10L  换算公式2.62L/min,所以10L=10/(2.62/60)=10/2.62*60 = 229.0
  C_FILTER3_10L_PLUS = (229),

  C_F1_ACC_Flow_10L = (437),       //2.62L/min换算加速1000倍，2.62/60*1000 = 43.66666
  C_F2_ACC_Flow_10L = (437),       //2.62L/min换算加速1000倍，2.62/60*1000 = 43.66666
  C_F3_ACC_Flow_10L = (437),       //2.62L/min换算加速1000倍，2.62/60*1000 = 43.66666
	
  C_F1TOTALLIFE_HOUR = (12*30*24),  //滤芯1总时间寿命
  C_F2TOTALLIFE_HOUR = (36*30*24), //滤芯2总时间寿命
  C_F3TOTALLIFE_HOUR = (12*30*24),  //滤芯3总时间寿命	
	
	C_F1TOTALLIFE_L = (8*1000),    //滤芯1总流量寿命.原水计算
	C_F2TOTALLIFE_L = (11*1000),	 //滤芯2总流量寿命
	C_F3TOTALLIFE_L = (4*1000),    //滤芯3总流量寿命
	
};
	/*wifi配置信息*/
#define	C_wifi_model  2403       //WiFi配置信息

#endif
/*时间常数*/
#define C_FILTER_TIMEMIN  (15*24) //滤芯预警时间
#define C_FILTER_FLOWMIN  (150) //滤芯预警流量值

#define C_FILTER_1H_HOUR  3600  //1小时等于3600S
#define C_FILTER_MAX_NUM 65000 //限制最大的数值
#define C_FILTER_10MAX_NUM 650000 //限制最大的数值
#define C_FLOW_PLUSE  1200  //1200个脉冲为1升
#define C_CLEANWAT_PULSE 900 //纯水是生活水的0.75倍

#define C_FLOW_PLUSE_10L  12000  //12000个脉冲为10升
#define C_CLEANWAT_PULSE_10L 9000 //纯水是生活水的0.75倍,10L

#define C_FLOW_PULSE_05L  600 //500ML出水量纯水
//#define C_CLEANWAT_PULSE_05L  450 //500ML净水出水量
#define C_CLEANWAT_PULSE_05L  600 //500ML净水出水量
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
	uint16_t flow;            //流量	
	uint8_t state;            //寿命状态		
}Filter_t;

//*****************************************************************************************************************	
/*显示板规格*/
extern xdata CS_TwoByte_Type g_dis_spec; //显示板的规格型号
extern xdata uint8_t g_dis_softver; //显示板的软件版本号

/*滤芯寿命*/
extern xdata Filter_t g_F1;    //滤芯CF
extern xdata Filter_t g_F2;    //滤芯RO
//extern xdata Filter_t g_F3;    //滤芯CB
extern xdata uint16_t g_Flife_L; //生活水脉冲

extern xdata uint32_t g_F1_FlowAcc;   //
extern xdata uint32_t g_F2_FlowAcc;   //
//extern xdata uint32_t g_F3_FlowAcc;

extern xdata uint8_t g_F1_Percent;  //滤芯1剩余寿命百分比
extern xdata uint8_t g_F2_Percent;  //滤芯2剩余寿命百分比
/*extern function---------------------------------------------*/
void filterCal_mainloop(void);
#endif




