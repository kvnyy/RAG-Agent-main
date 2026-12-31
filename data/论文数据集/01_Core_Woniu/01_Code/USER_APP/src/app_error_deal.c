//*****************************************************************************************************************	
//Copyright: chipsun 2020
//File name: error_deal.c
//brief RO机进水器中的漏水故障，泵频繁启停故障，缺水故障，低温故障，泵超时故障
//Author: 
//Version: V00
//Description:故障处理

//Others:
//Log:20201113 初版
//*****************************************************************************************************************	
#include "app_error_deal.h"
#include "app_work_statues.h"
#include "app_key_deal.h"
#include "api_hlpress_sw.h"
#include "api_adctds.h"
#include "api_canane_wifi_protocol.h"

//*****************************************************************************************************************	
///*define----------------------------------------*/

/*TDS故障*/
//enum{
//	C_TDSIN_ERR = 0X01,             //原水TDS故障
//	C_TDSOUT_ERR = 0X02,            //纯水TDS故障	
//};

/*globle variable-------------------------------*/
uint8_t g_Error_Flag = 0;      //故障寄存器  
uint8_t F_WaterLackWarn = 0;             //缺水预警标志
uint8_t F_WaterOverTime = 0;						 //超时保护预警
uint16_t g_WaterTime_cnt = 0;  //制水超时保护

/*Private Variable------------------------------*/
static uint16_t s_WaterLeakSampletime = 0;    //连续多久采集到漏水报警
static uint16_t s_WaterLackchk_delaytime = c_WaterLack_PumbNowork; //连续低压开关断开计时,上电检测缺水要直接报
static uint16_t s_WaterLackchktime = 0;       //泵工作时连续低压开关断开计时
//static xdata uint16_t s_BumpOnOfftime_cnt = 0;      //泵频繁启停时间累加
//static xdata uint16_t s_MotorOnTimer_Now = 0;       //当前的启停时间
//static xdata uint16_t s_MotorOnTimer_Last = 0;      //上一次的启停时间  
//static xdata uint8_t  s_TDSTemperLow_Timer = 0;     // TDS低温故障检测时间
//static xdata uint8_t  s_TDSFault_Time = 0;          //TDS故障时间计数，NTC故障 
//static xdata uint8_t  s_TDSINErr_Time = 0;          //原水TDS故障时间计数，
//static xdata uint8_t  s_TDSErr_buf = 0;             //TDS故障缓存

//static xdata uint16_t s_Pumblock_cnt = 0;           //泵堵转时间计时
//static xdata TimeDly_t s_ErrorDeal_TimeDly;         //uart处理的时机
static uint8_t  s_time100ms_cnt = 0;          //0.1S时基++ 
static uint8_t  s_time20ms_cnt = 0;           //0.1S时基++

//bit F_WorkTime_En = 0;                              //启动工作计时
//bit F_BumpOncnt_En = 0;                             //频繁启停计数标志

///*报警鸣叫声音的判断*/
//static xdata uint16_t s_ErrorBuzTime = 0;           //故障时蜂鸣器鸣叫的时间
//bit F_WorkOverTimeBuz = 0;

//bit F_WaterLeakBuz = 0;

/*function declare------------------------------*/
void WaterLeakDeal_fun(void);
//void WaterLackDeal_fun(void);
//void FrequentStartorStop_Deal_fun(void);
void BumpWorkOverTimeDeal_fun(void);
//void LowTemperatureDeal_fun(void);

/*Private function------------------------------*/
/**5ms
*@ Description:漏水故障判断
* @param req - none
* @param ind - none
* @return none
*/
void WaterLeakDeal_fun(void)
{
	uint16_t d_AD_temp = 0;
	uint8_t f_WaterLeakflag = 0;
	d_AD_temp = Get_WaterLeak_12bitAD();
  	/*AD阀值的判断*/
	if (d_AD_temp > c_Water_AD_Thresholds){
		f_WaterLeakflag = 1;
	}
	else if (d_AD_temp < (c_Water_AD_Thresholds - 16*3)){ 
		f_WaterLeakflag = 0; // 1448以下可靠判定为无漏水
	}
	/*连续一段时间内漏报*/
	if (f_WaterLeakflag == 1) {
		s_WaterLeakSampletime++;
		if (s_WaterLeakSampletime >= c_WaterLeak_SampleTime) {
			s_WaterLeakSampletime = c_WaterLeak_SampleTime;
			if (~g_Error_Flag & cf_Error3) {
				g_Error_Flag |= cf_Error3; // 设置漏水故障
			}
		}
	}
	else {
		if (s_WaterLeakSampletime > (c_WaterLeak_SampleTime - 3)){
			s_WaterLeakSampletime--;
		}
		else{
			s_WaterLeakSampletime = 0;
//			g_Error_Flag &= (~cf_Error3);
		}
	}
}

/**
*@ Description:缺水故障判断：泵未工作时:检测低压开关为断开状态，执行缺水报警
*  //泵工作时：连续90S检测到低压开关断开的状态，预警关闭泵和阀，5S内检测到低压
   //闭合则恢复工作，反之报警
   //5ms
* @param req - none
* @param ind - none
* @return none
*/
void WaterLackDeal_fun(void)
{ 
	/* 泵未工作 低压开关断开状态 */
	if ((g_State_SW & WorkStateB0_SWL) == 0) {
//		if ((g_State_Work == C_WorkState_Stop) || (g_State_Work == C_WorkState_WaterFull)){
//			if (~g_Error_Flag & cf_Error8){
//				s_WaterLackchk_delaytime++;
//				if (s_WaterLackchk_delaytime >= c_WaterLack_PumbNowork){
//					s_WaterLackchk_delaytime = c_WaterLack_PumbNowork;
//					g_Error_Flag |= cf_Error8;
//				}
//			}		
//		}
//		else {//泵工作中判断
			if ((g_State_Work >= C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr)){
				s_WaterLackchk_delaytime = 0;
				s_WaterLackchktime++;
				if (s_WaterLackchktime >= c_WaterLackFault_time) { // 10S后报警
					s_WaterLackchktime = c_WaterLackFault_time;
					if (~g_Error_Flag & cf_Error8) {
						g_Error_Flag |= cf_Error8;		// 设置缺水故障
					}
				}
				else if (s_WaterLackchktime >= c_WaterLackWarn_time){
					F_WaterLackWarn = 1;
				}
			}
//		}
	} //(g_State_SW & WorkStateB0_SWL) == 0)
	else {
		s_WaterLackchk_delaytime = 0;
		s_WaterLackchktime = 0;
		F_WaterLackWarn = 0;
		g_Error_Flag &= (~cf_Error8);
	}
}

/**
*@ Description:泵频繁启停故障，检测到跳动周期>=1S且相邻2次周期误差小于20%
* //的高压开关信号，判断为频繁启停，连续频繁启停20分钟，执行泵频繁启停保护
* //100ms
* @param req - none
* @param ind - none
* @return none
*/
//void FrequentStartorStop_Deal_fun(void)
//{
//	xdata uint16_t d_Error_Temp_Max;
//	xdata uint16_t d_Error_Temp_Min;
//	/*频繁启停判断*/
//	if (s_MotorOnTimer_Now < 1220){
//		//60*20*1+20
//		s_MotorOnTimer_Now++;
//	}
//	
//	if ((g_State_Work >= C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr)){
//		if (!F_BumpOncnt_En){
//			F_BumpOncnt_En = 1;
//			if (s_MotorOnTimer_Now < (20*60*1)){
//				d_Error_Temp_Max = s_MotorOnTimer_Last*20;
//				d_Error_Temp_Max = d_Error_Temp_Max/100;
//				d_Error_Temp_Min = s_MotorOnTimer_Last - d_Error_Temp_Max;
//				d_Error_Temp_Max = s_MotorOnTimer_Last + d_Error_Temp_Max;
//				if (s_MotorOnTimer_Now < (20*2)){
//					F_WorkTime_En = 1;
//				}
//				else{
//					if ((s_MotorOnTimer_Now > d_Error_Temp_Min) && (s_MotorOnTimer_Now < d_Error_Temp_Max)){
//						F_WorkTime_En = 1;
//					}
//					else{
//						F_WorkTime_En = 0;
//					}				
//				}
//			}	
//				s_MotorOnTimer_Last = s_MotorOnTimer_Now;
//				s_MotorOnTimer_Now = 0;
//		}
//		if(s_MotorOnTimer_Now > (20*60*1)){
//			// 制水超过1min 计时清零
//			F_WorkTime_En = 0;
//		}								 	
//	}
//	else{
//		F_BumpOncnt_En = 0;
//		if (s_MotorOnTimer_Now > (60*20*1)){
//			F_WorkTime_En = 0;
//		}
//	}
//	/*频繁启停计时*/
//	if (F_WorkTime_En){
//		if (~g_Error_Flag & cf_Error2){
//			s_BumpOnOfftime_cnt++;
//			if (s_BumpOnOfftime_cnt > c_FreqOnOff_Time){
//				F_WorkTime_En = 0;
//				s_BumpOnOfftime_cnt = 0;
//				g_Error_Flag |= cf_Error2;
//			}
//		}
//	}
//	else{
//		s_BumpOnOfftime_cnt = 0;
//	}
//	/*屏蔽泵频繁启停*/
//  
//}
/**
*@ Description:连续制水工作时间达到30分钟时，蜂鸣器提示预警，当达到33分钟，
* //执行超时保护，机器不工作 1s时基,放在定时中断立计时
* @param req - none
* @param ind - none
* @return none
*/
void BumpWorkOverTimeDeal_fun(void)
{
		if (~g_Error_Flag & cf_Error1){
//			g_WaterTime_cnt++;
			if (g_WaterTime_cnt > c_MotorWork_OverTimer_400G){ //连续制水一个小时水未满
				g_WaterTime_cnt = 0;
				g_Error_Flag |= cf_Error1; 	// 制水超时故障
			}
		}
	/*屏蔽泵超时*/
//	if (g_KeyType & SHIELDPROTECT_OK){
//		g_Error_Flag &= ~cf_Error1;
//		g_WaterTime_cnt = 0;
//	}
  
}

/**
*@ Description:当进水或出水NTC探测到的水温<=3.0℃
* //执行超时保护，机器不工作，重上电解除 20ms时基
* @param req - none
* @param ind - none
* @return none
*/
//void LowTemperatureDeal_fun(void)
//{
////	xdata TDS_Param_t tdsparam_temp;
////	/*TDS低温故障*/
////	if (Get_TDS_Statues(1) == NORMAL){
////			tdsparam_temp = Get_TDS_Parameters(1);
////			if (tdsparam_temp.Temperature <= 3){
////				if (~g_Error_Flag & cf_Error6){
////					s_TDSTemperLow_Timer++;
////					if (s_TDSTemperLow_Timer > 250){
////						s_TDSTemperLow_Timer = 0;
////						g_Error_Flag |= cf_Error6;
////					}
////				}
////			}
////			else {
////				s_TDSTemperLow_Timer = 0;				
////			}
////		}
//	/*TDS故障,NTC故障,包括TDS短路和断路*/
//#ifdef TDS_IN_EN 
//		if (Get_TDS_Statues(0) == FAULT){
//			s_TDSINErr_Time++;
//			if (s_TDSINErr_Time > 50){
//				s_TDSINErr_Time = 50;
//				s_TDSErr_buf |= C_TDSIN_ERR;
//			}
//		}
//		else{
//			s_TDSINErr_Time = 0;
//			s_TDSErr_buf &= ~C_TDSIN_ERR;
//		}
//#endif
//  /*出水TDS故障，包括TDS短路和断路*/  		
//		if (Get_TDS_Statues(1) == FAULT){
//			s_TDSFault_Time++;
//			if (s_TDSFault_Time > 50){
//				s_TDSFault_Time = 50;
//				s_TDSErr_buf |= C_TDSOUT_ERR;
//			}
//		}
//		else{
//			s_TDSFault_Time = 0;
//			s_TDSErr_buf &= ~C_TDSOUT_ERR;
//		}
//	  if (s_TDSErr_buf)
//		{//原水或纯水TDS有故障
//			g_Error_Flag |= cf_Error7;
//		}
//   	else
//		{
//			g_Error_Flag &= (~cf_Error7);
//		}			
//}

/**
*@ Description:RO机故障处理
* //时基5ms
* @param req - none
* @param ind - none
* @return none
*/
void Error_Deal_mainloop(void)
{
	WaterLeakDeal_fun();
	WaterLackDeal_fun();
	s_time100ms_cnt++;
	s_time20ms_cnt++;
	if (s_time20ms_cnt >= 2){
		/*20ms*/
//			LowTemperatureDeal_fun();
		s_time20ms_cnt = 0;
	}
	if(s_time100ms_cnt >= 5){
		/*50ms*/
//			FrequentStartorStop_Deal_fun();
		BumpWorkOverTimeDeal_fun();
		s_time100ms_cnt = 0;
	}
	/*串货故障*/
	if (g_wifi_flgoods_warn)
	{
		g_Error_Flag |= cf_Error4;
	}
	else
	{
		g_Error_Flag &= ~cf_Error4;
	}
	/*模组断线，没有交互*/
	if (g_allother_usr_flag.bits.g_f_wifi_lostline)
	{
		g_Error_Flag |= cf_Error5;
	}
	else
	{
		g_Error_Flag &= ~cf_Error5;
	}
}
