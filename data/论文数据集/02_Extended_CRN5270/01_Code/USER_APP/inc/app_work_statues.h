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
#include <dataconfig.h>
#include <datatype.h>

/*define----------------------------------------*/
/*待机显示时间*/
#define IDLDELAYTIME       (300)  //待机显示30S

/*工作表*/
typedef enum{
	C_WorkState_EnCon			= (0x03 << 6),	//没有被控制 Bit7、Bit6全为0表示没有
	C_WorkState_DnCon			= (0x00 << 6),	//被控制 Bit7、Bit6全为1表示驱动板处于控制状态
	C_WorkState_Hand			= (0x03 << 4),	//Bit5、Bit4全为1表示驱动板处于手动控制状态（手动控制需要广播的工作状态待定）
	C_WorkState_Auto			= (0x00 << 4),	//Bit5、Bit4全为1表示驱动板处于手动控制状态（自动控制需要广播的工作状态如下）

	C_WorkState_Stop			= 0xF0,			    //不工作 驱动板不制水，出现这样的状态为从机发送了停止命令，如WiFi控制停机
	C_WorkState_Water			= 0xF1,			    // 制水 驱动板处于制水工作状态
	C_WorkState_RstFClrA		= 0xF2,			  //冲洗1 冲洗状态1，适用于只有进水电磁阀的机型
	C_WorkState_RstFClrB		= 0xF3,			  //冲洗2 冲洗状态2（冲洗时打开龙头会切换为制水的），适用于有进水电磁阀，废水电磁阀的机型
	C_WorkState_RstFClrC		= 0xF4,			  //冲洗3 冲洗状态3，适用于有进水电磁阀、废水电磁阀、排水电磁阀的机型
	C_WorkState_ForceFClrD	= 0xF5,			  //冲洗4 强制冲洗状态（强制冲洗时打开龙头不会切换为制水），适用于有进水电磁阀和废水电磁阀的机型
	C_WorkState_FClrWarn		= 0xF6,			  //冲洗5 冲洗提醒，用户打开龙头累计出水
	C_WorkState_HolidayClr	= 0xF7,			  //冲洗6 假日冲洗状态，打开进水电磁阀和假日阀

	C_WorkState_NoWaterInA	= 0xF8,			  //净水龙头，不工作，打开进水电磁阀
	
	C_WorkState_WaterLack		= 0xFE,			  //缺水 驱动板处于缺水状态
	C_WorkState_WaterFull		= 0xFF,			  //满水 驱动板处于满水状态
}WORK_STATUES_T;

/*冲洗时间*/
enum{
	C_WorkClrTimer_20s			= (20),       //单位S   
	C_WorkForceCLrT_5min    = (5*60),     //n*1S
	C_WorkForceCLrT_1min    = (1*60),     //n*1S
	C_WorkWarnClrT_15min    = (15*60),    //n*1s
	C_WorkWarnClrT_30min    = (30*60),    //n*1s
	C_WorkAddTime_2h        = (2*60*60),  //n*1s
	C_WorkNouse_24h         = (24*60),    //n*1min
	C_WorkNouse_12h         = (12*60),    //n*1min
	C_WorkNouse_8h         = (8*60),      //n*1min	
	C_WorkHolidayTimer_60S  = (60),       //60S
	C_WorkHolidayTimer_120S  = (120),     //120S	
	C_HolidayNouseT_5min   = (60*5),      //5min
	C_HolidayNouseT_10min   = (60*10),    //10min	
};

/*7字龙头出水容量*/

/*globle variable-------------------------------*/
extern xdata WORK_STATUES_T g_State_Work;	// RO机工作状态
extern xdata WORK_STATUES_T g_Cmd_Work;   // RO机下发的工作状态指令

extern xdata uint16_t g_FilterClrTimer;       //上电冲洗
extern xdata uint16_t g_FClrWarnTimer;        //滤芯冲洗提醒
extern xdata uint16_t g_Force_ClrTimer;       //强制膜前冲洗
extern xdata uint16_t g_Holiday_ClrTimer;     //假日阀冲洗时间

extern xdata uint8_t g_OutWat_Cap;            //出水容量
//extern xdata uint16_t g_IDLdelay_Time;      //待机寿命指示灯显示延时30S
/*globle bit------------------------------------*/
/*主循环工作的时基*/
extern bit g_f_10ms_timebase;         //5ms的时基
extern bit g_f_100ms_timebase;        //100ms的时基
extern bit g_f_1s_timebase;           //1S时基 
extern bit g_f_3S_stop;               //3S停机标志

/*function--------------------------------------*/
void WorkScan_mainloop(void);
void WorkTime_1S_callback(void);
void WorkHandle_Control(uint8_t fact_step);
#endif












