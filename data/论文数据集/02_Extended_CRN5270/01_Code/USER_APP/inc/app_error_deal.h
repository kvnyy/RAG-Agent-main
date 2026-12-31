//*****************************************************************************************************************	
//Copyright: chipsun 2020
//File name: error_deal.h
//brief RO机进水器中的漏水故障，泵频繁启停故障，缺水故障，低温故障，泵超时故障
//Author: 
//Version: V00
//Description:故障处理

//Others:
//Log:20201118 初版
//*****************************************************************************************************************	
#ifndef ERROR_DEAL_H
#define ERROR_DEAL_H
//*****************************************************************************************************************	
#include <dataconfig.h>
#include <datatype.h>

/*define-----------------------------------------*/
/*故障的对应值*/
	#define cf_Error1		(0x01<<0)						//泵超时故障
	#define cf_Error2		(0x01<<1)						//泵频繁启停
	#define cf_Error3		(0x01<<2)						//漏水故障
	#define cf_Error4		(0x01<<3)						//泵断路
	#define cf_Error5		(0x01<<4)						//泵堵转
	#define cf_Error6		(0x01<<5)						//低温故障
	#define cf_Error7		(0x01<<6)						//TDS故障
	#define cf_Error8		(0x01<<7)						//缺水故障
	#define cf_Error_Work	(~(cf_Error7))		//故障时，产品继续工作的相关位

/*故障处理的时基*/
#define ROERROR_TIMEBASE		10         //时基5ms

/*漏水保护的阀值*/
enum{
	c_Water_ADBuf_Peak = 1600,          //探针的AD值阀值，水质在10ppm~15ppm之间要报警
	c_Water_ADBuf_PCB = 3059,           //PCB漏报板
	c_Water_ADBuf_5265 = 200,           //5265,5267,5268漏报端子
};
//根据实际的漏水保护器选择
#define c_Water_AD_Thresholds  c_Water_ADBuf_Peak
#define c_WaterLeak_SampleTime 200    //漏水达到阀值持续多久时间报警（3S）,加上采样的时间

/*缺水保护时间*/
enum{
	c_WaterLackWarn_time = (90000/ROERROR_TIMEBASE),      //90S预警
	c_WaterLackFault_time = (95000/ROERROR_TIMEBASE),     //95S缺水保护
	c_WaterLack_PumbNowork = (5000/ROERROR_TIMEBASE)      //泵未工作的时候5S报警
};

/*泵频繁启停保护时间*/
enum{
	c_FreqOnOff_Time  = (20*60*20),                       //泵频繁启停持续时间n*0.1S
};

/*频繁启停超过一定的时间3min清掉回流动作的时间*/
#define c_Freq3min_Time   (20*60*3)                     //泵频繁启停持续时间n*0.1S

#define C_MotorWork_OverFlow   160              //超时制水160*0.5L = 80L           
/*泵超时保护的定义*/
enum{
	c_MotorWork_OverTimer_8min	= (60*8),			  // 泵连续工作超时时间,8min,n*1s
	c_MotorWork_OverTimer_20min	= (60*20),			  // 泵连续工作超时时间,8min,n*1s	
	c_MotorWork_OverTimer_400G	= (60*33),			// 泵连续工作超时时间,33min,n*1s
	c_MotorWork_WarnTimer_400G	= (60*30),			// 泵连续工作警告时间,30min，达到此时间开始警告报警	
	c_MotorWork_OverTimer_75G	= (60*120),					// 泵连续工作超时时间,120min,n*1s
};

/*Globle Variable---------------------------------------------*/
extern xdata uint8_t g_Error_Flag;      //故障寄存器         
extern bit F_WaterLackWarn;             //缺水预警标志
extern bit F_WaterOverTime;							//超时保护预警	
extern xdata uint16_t g_WaterTime_cnt;  //制水超时保护时间，时间不准，所以放大定时器里计时

extern xdata uint16_t g_WaterTime_pulse; //单次制水的脉冲
extern xdata uint8_t g_WaterTime_flow;   //单次制水的升数

extern xdata uint16_t g_SingClenWat_pulse;   //单次生活水脉冲
extern xdata uint8_t g_SingClenWat_flow;     //单次生活水流量
/*为了在频繁启停的时候不至于出现一次回流动作*/
/*需要判断出现频繁启停5分钟内*/
extern bit F_WorkTime_En;                       //启动工作计时
extern bit F_PurOut_CapOK;                      //纯水出水量到达
extern bit F_ClenOut_CapOk;                     //净水出水量到达
extern bit F_WorkOver_Stop;                     //超时停机断水
extern xdata uint16_t s_BumpOnOfftime_cnt;      //泵频繁启停时间累加
/**
*@ Description:RO机故障处理
* //时基5ms
* @param req - none
* @param ind - none
* @return none
*/
void Error_Deal_mainloop(void);  
#endif







