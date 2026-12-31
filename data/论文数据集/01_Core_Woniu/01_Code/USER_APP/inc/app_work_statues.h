/*************************************************
Copyright: chipsun 2020
File name: workstatues.h
Author: 
Version: V00
Description:RO机的工作状态

Others:
Log:20200611 初版
*************************************************/
#ifndef WORKSTATUES_H
#define WORKSTATUES_H
/*include---------------------------------------*/
#include <datatype.h>

/*define----------------------------------------*/
/*待机显示时间*/
#define IDLDELAYTIME       (300)  //待机显示30S

/*工作表*/
typedef enum{
	C_WorkState_Stop			= 0xF0,			  //不工作 驱动板不制水，出现这样的状态为从机发送了停止命令，如WiFi控制停机
	C_WorkState_Water			= 0xF1,			  //制水 驱动板处于制水工作状态
	C_WorkState_RstFClrA		= 0xF2,			  //冲洗1 冲洗状态1，适用于只有进水电磁阀的机型
	C_WorkState_RstFClrB		= 0xF3,			  //冲洗2 冲洗状态2（冲洗时打开龙头会切换为制水的），适用于有进水电磁阀，废水电磁阀的机型
	C_WorkState_RstFClrC		= 0xF4,			  //冲洗3 冲洗状态3，适用于有进水电磁阀、废水电磁阀、排水电磁阀的机型
	C_WorkState_ForceFClrD		= 0xF5,			  //冲洗4 强制冲洗状态（强制冲洗时打开龙头不会切换为制水），适用于有进水电磁阀和废水电磁阀的机型
	C_WorkState_FClrWarn		= 0xF6,			  //冲洗5 冲洗提醒，用户打开龙头累计出水
	C_WorkState_HolidayClr		= 0xF7,			  //冲洗6 假日冲洗状态，打开进水电磁阀和假日阀

	C_WorkState_NoWaterInA		= 0xF8,			  //净水龙头，不工作，打开进水电磁阀
	
	C_WorkState_WaterLack		= 0xFE,			  //缺水 驱动板处于缺水状态
	C_WorkState_WaterFull		= 0xFF,			  //满水 驱动板处于满水状态
}WORK_STATUES_T;

/*冲洗时间*/
enum{
  	C_PWON_CLRTime          = (30),       //上电开机冲洗
	C_Hand_CLRTime          = (18),       //手动冲洗
	C_Full_CLRTime          = (18),       //单次制水大于30min，满水冲洗时间
	C_Full_CLR8s            = (8),        //单次制水小于30min，满水冲洗时间
	C_Fresh_CLRTime         = (18),       //保鲜冲洗时间
	C_SINGLEWATTIME         = (30*60),    //单次制水时间
	C_WorkAddTime_2h        = (2*60*60),  //n*1s
	C_WorkNouse_24h         = (24*60),    //n*1min
};

//*工作标志位*/
typedef union{
	uint8_t work_usr_flag;
	struct{
		uint8_t g_f_10ms_timebase : 1;
		uint8_t g_f_100ms_timebase : 1;
		uint8_t g_f_1s_timebase : 1;
		uint8_t g_f_pw_startwork :1;
		uint8_t g_f_factory_en : 1;
		uint8_t g_f_PUMB_on : 1;
		uint8_t g_f_Hsw_hlevel : 1;
		uint8_t g_f_00time_clrlock : 1;
	}bits;
}WORK_USR_FLAG_T;

//*工作标志位*/
typedef union{
	uint8_t all_usr_flag;
	struct{
		uint8_t g_f_ledflashslow : 1;
		uint8_t g_f_savebottle_rem : 1;
		uint8_t g_f_wifinocnn_work : 1;  	//允许客户产线测试用，在没有联网的情况下也能使用
		uint8_t g_f_wifinocnn_work_en : 1; 	//上电10S内允许操作屏蔽wifi不联网不能工作的模式
		uint8_t g_f_wifi_lostline : 1;  	//wifi模组断线或者没有数据交互
		uint8_t g_reserve : 3;
	}bits;
}ALLOTHER_USR_FLAG_T;

/*globle variable-------------------------------*/
extern WORK_STATUES_T g_State_Work;	// RO机工作状态
extern WORK_STATUES_T g_Cmd_Work;   // RO机下发的工作状态指令

extern uint16_t g_FilterClrTimer;       //水满冲洗
//extern xdata uint16_t g_FClrWarnTimer;        //滤芯冲洗提醒
extern uint16_t g_Force_ClrTimer;       //开机冲洗和手动冲洗
//extern xdata uint16_t g_Holiday_ClrTimer;     //假日阀冲洗时间

//extern xdata uint16_t g_IDLdelay_Time;        //待机寿命指示灯显示延时30S
/*globle bit------------------------------------*/
/*主循环工作的时基*/
extern volatile WORK_USR_FLAG_T g_work_usr_flag;
extern volatile ALLOTHER_USR_FLAG_T g_allother_usr_flag; //
//extern bit g_f_10ms_timebase;            //5ms的时基
//extern bit g_f_100ms_timebase;           //100ms的时基
//extern bit g_f_1s_timebase;              //1S时基 

//extern bit g_f_pw_startwork;             //上电延时开机
//extern bit g_f_factory_en;               //进入厂测使能
/*function--------------------------------------*/
void WorkScan_mainloop(void);
void WorkTime_1S_callback(void);
//void WorkHandle_Control(uint8_t fact_step); 
#endif












