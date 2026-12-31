/*************************************************
Copyright: chipsun 2020
File name: error_deal.c
brief RO机的工作状态
Author: 
Version: V00
Description:RO机的工作状态

Others:
Log:20200611 初版
*************************************************/
#include "..\MCU_DRV\inc\drv_valve.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_HALL\inc\time_base.h"
#include "..\USER_APP\inc\app_error_deal.h"
#include "..\USER_HALL\inc\api_uart_protocol.h"
#include "..\USER_HALL\inc\api_hlpress_sw.h"
#include "..\USER_HALL\inc\api_faucet_protocol.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_APP\inc\app_wifi_app.h"

/*define---------------------------------------*/
#define C_MOTORWAITONTIME		(3)			// 等60ms后再开泵
#define C_MOTORWAITOFFTIME	(25)	  // 等500ms后关闭电磁阀
/*globle variable------------------------------*/
xdata WORK_STATUES_T g_State_Work = C_WorkState_WaterFull;		 // RO机工作状态
xdata WORK_STATUES_T g_Cmd_Work = C_WorkState_WaterFull;      // RO机下发的工作状态指令

xdata uint16_t g_FilterClrTimer = 0;       //上电冲洗
xdata uint16_t g_FClrWarnTimer = 0;        //滤芯冲洗提醒
xdata uint16_t g_Force_ClrTimer = 0;       //强制膜前冲洗
xdata uint16_t g_Holiday_ClrTimer = 0;     //假日阀冲洗时间

xdata uint8_t g_OutWat_Cap = 0;            //单次出水容量
//xdata uint16_t g_IDLdelay_Time = 0;       //待机寿命指示灯显示延时30S
/*globle bit------------------------------*/
bit g_f_10ms_timebase = 0;    //5ms的时基
bit g_f_100ms_timebase = 0;   //100ms的时基
bit g_f_1s_timebase = 0;      //1S时基
bit g_f_3S_stop = 0;          //3S停机标志
/*private variable-----------------------------*/
static xdata uint8_t s_WorkOnTimer_cnt = 0;		// 泵开的等待时间
static xdata uint8_t s_WorkOffTimer_cnt = 0;	// 泵关的等待时间
static xdata uint8_t s_WorkScan_20ms = 0;     //20ms扫描一次工作状态

static xdata uint16_t s_WorkWaterAddTime = 0; //单位秒
static xdata uint16_t s_WorkNouse_min = 0;    //单位分
static xdata uint8_t s_WorkNouse_1s = 0;      //
static xdata uint16_t s_HolidayNouseT_cnt = 0;//首杯鲜活水计时

/*private bit---------------------------------*/
bit f_HolidayNouse_10min = 0; //制水之后5分钟计时标志 
bit f_8h_holiday_en = 0;      //12小时回流冲洗计时使能
bit f_HolidayClr = 0;         //鲜活水产生的冲洗
bit f_NouseClr = 0;           //简易回流
bit f_Swap_Clr = 0;           //跳过冲洗
/*function declare-----------------------------*/
void Work_On(void);               //泵打开
void Work_Off(void);              //泵关闭
void Work_Stop(void);             //停机状态
void Work_Water(void);            //制水状态
void Work_ForceFClrD(void);       //开机冲洗，强制冲洗状态
void Work_RstFClrB(void);         //排水冲洗，制水优先
void Work_ROFClrWarn(void);       //滤芯冲洗提醒
void Work_HolidayClr(void);       //回流冲洗，制水优先
void Work_RoCmd(void);
/*Private function-----------------------------*/
/**
*@ Description:秒时基,1S的中断回调函数
* @param req - none
* @param ind - none
* @return none
*/
void WorkTime_1S_callback(void)
{
	/*上电冲洗时间*/
	if (g_FilterClrTimer){
		if (g_State_Work == C_WorkState_RstFClrB){
			g_FilterClrTimer--;
			if (g_FilterClrTimer == 0)
			{
				if (g_WIFIUse_flag.bits.b_keyclr_app_f)
				{
					g_WIFIUse_flag.bits.b_keyclr_app_f = 0;
				}
			}			
		}
	}
	/*龙头打开冲洗时间*/
	if (g_FClrWarnTimer){
		if (g_State_Work == C_WorkState_FClrWarn){
			g_FClrWarnTimer--;
		}
	}
	/*Ro膜强制冲洗时间*/
	if (g_Force_ClrTimer){
		if (g_State_Work == C_WorkState_ForceFClrD){
			g_Force_ClrTimer--;
		}
	}
	/*假日冲洗时间*/
	if (g_Holiday_ClrTimer){
		if (g_State_Work == C_WorkState_HolidayClr){
			g_Holiday_ClrTimer--;
			if (g_Holiday_ClrTimer == 0)
			{
				f_8h_holiday_en = 1;
				f_HolidayClr = 0;    //鲜活水产生的冲洗
        f_NouseClr = 0;       //简易回流
			}
		}
	}
  /*超时停机*/
  if ((g_State_Work == C_WorkState_Water) || (g_State_Work == C_WorkState_FClrWarn)){
		/*制水超时计时*/
		g_WaterTime_cnt++;		
	}		
	/*自清洁冲洗*/
	if (g_State_Work == C_WorkState_Water){
		s_WorkWaterAddTime++;

		/*清待机计时*/
		s_WorkNouse_min = 0;
		s_WorkNouse_1s = 0;
	}
	else{
		if (f_HolidayNouse_10min){
			s_HolidayNouseT_cnt++;
		}
		else {
			s_WorkNouse_1s++;
		}		
	}
}

/**
*@ Description:主函数里面调用工作状态
* @param req - none
* @param ind - none
* @return none
*/
void WorkScan_mainloop(void)
{
	/*工作指令*/
	Work_RoCmd();
	/*工作指令*/
	s_WorkScan_20ms++;
	if(s_WorkScan_20ms >= 2)
	{
		s_WorkScan_20ms = 0;
		if ((g_Error_Flag & cf_Error_Work) || g_F_RX_Error)
		{//有故障
			Work_Off();
			g_State_Work = C_WorkState_Stop;
      /*关闭净水的出水阀*/
      P_CLEAN_VALVE_OFF;     			
		}
		else if (g_KeyType & FACTORYSET_OK)
		{//恢复出厂设置
			Work_Off();
			g_State_Work = C_WorkState_Stop;
			/*关闭净水的出水阀*/
      P_CLEAN_VALVE_OFF;			
		}
		else if (!g_f_3S_stop)
		{//上点3S停机
			Work_Off();
			g_State_Work = C_WorkState_Stop;
			/*关闭净水的出水阀*/
      P_CLEAN_VALVE_OFF;			
		}
    else if (g_TestMode_Step == C_FacTest_TDSOUT)
		{//为了测试出水的TDS值
			Work_Off();
			g_State_Work = C_WorkState_Water;
		}			
		else
		{//正常冲洗动作
			switch(g_Cmd_Work)
			{
				case C_WorkState_Stop:
					Work_Off();
					g_State_Work = C_WorkState_Stop;					
					break;
				case C_WorkState_ForceFClrD:
					Work_ForceFClrD();
					break;
				case C_WorkState_RstFClrB:
					Work_RstFClrB();
					break;
				case C_WorkState_FClrWarn:
					Work_ROFClrWarn();
					break;
				case C_WorkState_HolidayClr:
					Work_HolidayClr();
					break;
				case C_WorkState_Water:
					Work_Water();
					break;
				default:
					Work_Off();
				  g_State_Work = C_WorkState_WaterFull;
					break;
			}
			/*开生活水*/
			if (g_State_SW & WorkStateB0_ClenWat_SW)
			{//净水器开
				P_CLEAN_VALVE_ON;
			}
			else
			{
				P_CLEAN_VALVE_OFF;
			}
		}		
	}
}

/**
*@ Description:执行什么指令
* @param req - none
* @param ind - none
* @return none
*/
void Work_RoCmd(void)
{
	/*厂测板操作跳过冲洗时间*/
	/*按键操作跳过冲洗*/
	if (g_KeyType & SKIPWASH_OK)
	{
		g_KeyType &= ~SKIPWASH_OK;
    f_Swap_Clr = 1;		
	}
	if ((g_FilterAcc_CMD & C_Disp_AccTF) == C_Disp_AccTF){
		/*产测板长按左键加右键3S*/
	 f_Swap_Clr = 1;			
	}
	/*跳过冲洗*/
	if (f_Swap_Clr){
		f_Swap_Clr = 0;
		g_Force_ClrTimer = 0;
		g_Holiday_ClrTimer = 0;
		g_FilterClrTimer = 0;
		g_FClrWarnTimer = 0;
	}
	/**/
	if (g_Force_ClrTimer > 0){
		/*强制RO膜冲洗*/
		g_Cmd_Work = C_WorkState_ForceFClrD;
		g_FilterClrTimer = 0;
	}
	else if (g_Holiday_ClrTimer > 0){
		/*假日阀冲洗*/
		g_Cmd_Work = C_WorkState_HolidayClr;
	}
	else if (g_FilterClrTimer > 0){
		/*RO膜冲洗20S*/
		if (g_FClrWarnTimer > 0){
			if (g_State_Work == C_WorkState_Water){
				g_Cmd_Work = C_WorkState_FClrWarn;
			}
			else if ((g_State_Work == C_WorkState_WaterFull) || (g_State_Work == C_WorkState_Stop)){
				g_Cmd_Work = C_WorkState_RstFClrB;
			}
			else if (g_State_Work == C_WorkState_HolidayClr){
				g_Cmd_Work = C_WorkState_RstFClrB;
			}
			else{
				g_Cmd_Work = g_Cmd_Work;
			}
		}
		else{
			g_Cmd_Work = C_WorkState_RstFClrB;
		}
	}
	else if (g_FClrWarnTimer > 0){
		/*龙头冲洗提醒*/
		g_Cmd_Work = C_WorkState_FClrWarn;
	}
	else{
		/*制水*/
		g_Cmd_Work = C_WorkState_Water;
	}
	/*冲洗动作判断*/
	if (s_WorkWaterAddTime >= C_WorkAddTime_2h)
	{/*累积制水*/
		s_WorkWaterAddTime = 0;
//		g_FilterClrTimer = C_WorkClrTimer_20s;
	}
	/*回流冲洗功能*/
	if (s_HolidayNouseT_cnt >= C_HolidayNouseT_10min)
	{//计时10分钟
		s_HolidayNouseT_cnt = 0;
		f_HolidayNouse_10min = 0;
		if (TDSIN_Param.TDS_Value < 100)
		{
			g_Holiday_ClrTimer = C_WorkHolidayTimer_60S;
		}
		else
		{
			g_Holiday_ClrTimer = C_WorkHolidayTimer_120S;			
		}
		g_WIFIFLASH_f.bits.b_flash_holyclr = 1;	
		f_HolidayClr = 1; 
	}
  /*屏蔽回流功能*/
	if (g_KeyType & SHIELDHOLYCLR_OK)
	{
		s_HolidayNouseT_cnt = 0;
		f_HolidayNouse_10min = 0;
		if (f_HolidayClr)
		{
			f_HolidayClr = 0;
			g_Holiday_ClrTimer = 0;
			g_WIFIFLASH_f.bits.b_flash_holyclr = 0;			
		}
	}
	
	if (g_State_Work == C_WorkState_FClrWarn)
	{
		s_HolidayNouseT_cnt = 0;
		f_8h_holiday_en = 0;
		s_WorkNouse_min = 0;
		f_HolidayClr = 0;    //鲜活水产生的冲洗
    f_NouseClr = 0;      //简易回流		
	}
	else if (g_State_Work == C_WorkState_RstFClrB)
	{
		s_HolidayNouseT_cnt = 0;
		f_HolidayNouse_10min = 1;	
		f_HolidayClr = 0;    //鲜活水产生的冲洗
    f_NouseClr = 0;       //简易回流		
	}
	/*龙头反馈信号处理，当接收到龙头打开的时候清楚假日冲洗*/
//	if ((g_Tap_SW & C_TAPSW_CHK_EN) && (g_Tap_SW & C_TAPSW_ON_OFF) && (g_State_SW&WorkStateB0_SWH))
  if (g_State_Work == C_WorkState_Water)
	{
		s_HolidayNouseT_cnt = 0;
		f_HolidayNouse_10min = 1;
		g_Holiday_ClrTimer = 0;
    f_8h_holiday_en = 0;
		f_HolidayClr = 0;    //鲜活水产生的冲洗
    f_NouseClr = 0;       //简易回流		
	}
	
	/*频繁启停的超过一段时间之后清掉回流的标志时间*/
	if (F_WorkTime_En){
		if (s_BumpOnOfftime_cnt >= c_Freq3min_Time)
		{//清回流计时
			s_HolidayNouseT_cnt = 0;
			f_8h_holiday_en = 0;
		}
	}
	/*自清洁冲洗功能*/
	if (s_WorkNouse_1s >= 60)
	{//1min时基
		s_WorkNouse_1s = 0;
//		if (f_8h_holiday_en)
//		{//8小时回流计时使能
			s_WorkNouse_min++;
			if (s_WorkNouse_min >= C_WorkNouse_8h)
			{//12小时未制水，回流冲洗
				s_WorkNouse_min = 0;
				g_Holiday_ClrTimer = C_WorkHolidayTimer_60S;
				f_8h_holiday_en = 0;
				f_NouseClr = 1;
				g_WIFIFLASH_f.bits.b_flash_nouseclr = 1;				
			}
//	  }
	}
	
	/*屏蔽简易回流*/
	if (g_KeyType & SHIELDNOUSERCLR_OK)
	{
		f_8h_holiday_en = 0;
		s_WorkNouse_min = 0;
		s_WorkNouse_1s = 0;		
		if (f_NouseClr)
		{
			f_NouseClr = 0;
			g_Holiday_ClrTimer = 0;
			g_WIFIFLASH_f.bits.b_flash_nouseclr = 0;
		}
	}
}

/**
*@ Description:制水动作
* @param req - none
* @param ind - none
* @return none
*/
void Work_Water(void)
{
	if(g_State_SW & WorkStateB0_SWH)
	{//有高压开关信号
		if (g_State_SW & WorkStateB0_SWL)
		{
			Work_On();
//			P_CTRL_UV_ON;
			P_PURE_VALVE_ON;
			P_WAST_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
			g_State_Work = C_WorkState_Water;			
		}
		else
		{
			if(F_WaterLackWarn)
			{
				Work_Off();
				g_State_Work = C_WorkState_WaterLack;
			}
		}
	}
	else
	{//没有高压开关信号	
		Work_Off();
		g_State_Work = C_WorkState_WaterFull;
	}	
}

/**
*@ Description:上电冲洗
* @param req - none
* @param ind - none
* @return none
*/
void Work_RstFClrB(void)
{
  if (g_State_SW & WorkStateB0_SWH)
	{
		Work_Water();
	}
	else if (g_State_SW & WorkStateB0_ClenWat_SW)
	{
		Work_Off();
		g_State_Work = C_WorkState_WaterFull;			
	}	
	else
	{
		if (g_State_SW & WorkStateB0_SWL)
		{
			Work_On();
			P_WAST_VALVE_ON;
//			P_CTRL_UV_OFF;
			P_PURE_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
			
			g_State_Work = C_WorkState_RstFClrB;
		}
		else
		{
			if(F_WaterLackWarn)
			{
				Work_Off();
				g_State_Work = C_WorkState_WaterLack;				
			}
			else if (g_State_Work == C_WorkState_Water)
			{
				Work_On();
				P_WAST_VALVE_ON;
//				P_CTRL_UV_OFF;
				P_GARRETNIGHT_VALVE_OFF;				
				g_State_Work = C_WorkState_RstFClrB;				
			}
		}
	}
}
/**
*@ Description:强制冲洗
* @param req - none
* @param ind - none
* @return none
*/
void Work_ForceFClrD(void)
{
	if (g_State_SW & WorkStateB0_SWL)
	{
		if (g_State_SW & WorkStateB0_SWH)
		{
			if (g_FClrWarnTimer)
			{
				Work_ROFClrWarn();
			}
			else
			{
				Work_Water();				
			}
		}
		else if (g_State_SW & WorkStateB0_ClenWat_SW)
		{
			Work_Off();
			g_State_Work = C_WorkState_WaterFull;			
		}
		else
		{
			Work_On();
			P_WAST_VALVE_ON;
	//		P_CTRL_UV_OFF;
			P_PURE_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
			g_State_Work = C_WorkState_ForceFClrD;			
		}		
	}
	else
	{
		if(F_WaterLackWarn)
		{
			Work_Off();
			g_State_Work = C_WorkState_WaterLack;				
		}		
	}
}
/**
*@ Description:龙头冲洗
* @param req - none
* @param ind - none
* @return none
*/
void Work_ROFClrWarn(void)
{
	if(g_State_SW & WorkStateB0_SWH)
	{//高压开关
		if (g_State_SW & WorkStateB0_SWL)
		{//低压开关
			P_WAST_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
//			P_CTRL_UV_OFF;
			P_PURE_VALVE_ON;
			Work_On();
			g_State_Work = C_WorkState_FClrWarn;
		}
		else
		{
			if (F_WaterLackWarn)
			{
				Work_Off();
				g_State_Work = C_WorkState_WaterLack;				
			}
			else
			{
				if(g_State_Work == C_WorkState_Water)
				{
						P_WAST_VALVE_OFF;
						P_GARRETNIGHT_VALVE_OFF;
//						P_CTRL_UV_OFF;
					  P_PURE_VALVE_ON;
						Work_On();					  
						g_State_Work = C_WorkState_FClrWarn;					
				}
			}
		}
	}
	else
	{
		Work_Off();
		g_State_Work = C_WorkState_WaterFull;		
	}
}

/**
*@ Description:回流冲洗
* @param req - none
* @param ind - none
* @return none
*/
void Work_HolidayClr(void)
{
	if (F_WaterLackWarn)
	{
		Work_Off();
		g_State_Work = C_WorkState_WaterLack;				
	}
	else
	{
//		if ((g_Tap_SW & C_TAPSW_CHK_EN) && (g_Tap_SW & C_TAPSW_ON_OFF) && (g_State_SW&WorkStateB0_SWH)){
		if(g_State_SW&WorkStateB0_SWH){
			Work_Water();
		}
		else if (g_State_SW & WorkStateB0_ClenWat_SW)
		{
			Work_Off();
			g_State_Work = C_WorkState_WaterFull;			
		}
		else
		{/*执行回流冲洗*/
			P_GARRETNIGHT_VALVE_ON;
//			P_CTRL_UV_OFF;
			P_PURE_VALVE_OFF;
			P_WAST_VALVE_OFF;
			Work_On();
			g_State_Work = C_WorkState_HolidayClr;
		}
	}
}

/**
*@ Description:泵开启时间
* @param req - none
* @param ind - none
* @return none
*/
void Work_On(void)
{
//	P_IN_VALVE_ON;
	s_WorkOffTimer_cnt = 0;
//	s_WorkOnTimer_cnt++;
//	if (s_WorkOnTimer_cnt >= C_MOTORWAITONTIME)
//	{//延时开泵
//		s_WorkOnTimer_cnt = C_MOTORWAITONTIME;
		P_RO_BUMP_ON;
//	}
}
/**
*@ Description:延时关泵
* @param req - none
* @param ind - none
* @return none
*/
void Work_Off(void)
{
	P_RO_BUMP_OFF;
//	P_CTRL_UV_OFF;
	s_WorkOnTimer_cnt = 0;
	s_WorkOffTimer_cnt++;
	if (s_WorkOffTimer_cnt >= C_MOTORWAITOFFTIME)
	{//延时关阀
		s_WorkOffTimer_cnt = C_MOTORWAITOFFTIME;
//		P_IN_VALVE_OFF;
		P_WAST_VALVE_OFF;
		P_GARRETNIGHT_VALVE_OFF;
		/*增加关闭纯水出水阀*/
		P_PURE_VALVE_OFF;
	}
}

/*
*@description:厂测板手动控制电磁阀
*@param:none
*@param:none
*@return:none
};
*/
void WorkHandle_Control(uint8_t fact_step)
{
	switch (fact_step){
		case C_FacTest_ValveIN:
			/*进水阀*/
//		  P_IN_VALVE_ON;
		  P_RO_BUMP_ON;
//			P_CTRL_UV_OFF;
			P_WAST_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
      P_CLEAN_VALVE_OFF;
      P_PURE_VALVE_OFF;		
		break;
		case C_FacTest_ValveOut:
			/*废水阀*/
		  P_WAST_VALVE_ON;
			P_RO_BUMP_OFF;
			P_GARRETNIGHT_VALVE_OFF;
      P_CLEAN_VALVE_OFF;
      P_PURE_VALVE_OFF;			
//		  P_CTRL_UV_OFF;
//		  P_IN_VALVE_OFF;
		break;
		case C_FacTest_ValveWa:
			/*回流阀*/
		   P_GARRETNIGHT_VALVE_ON;
//		  P_CTRL_UV_ON;
			P_RO_BUMP_OFF;
			P_WAST_VALVE_OFF;
      P_CLEAN_VALVE_OFF;
      P_PURE_VALVE_OFF;		  
//		  P_IN_VALVE_OFF;		  
		break;
		case C_FacTest_ValveD:
			/*测试纯水阀*/
      P_PURE_VALVE_ON;
//		  P_IN_VALVE_OFF;
      P_RO_BUMP_OFF;
//		  P_CTRL_UV_OFF;
		  P_WAST_VALVE_OFF;
		  P_GARRETNIGHT_VALVE_OFF;
      P_CLEAN_VALVE_OFF;		  
		break;
		case C_FacTest_ValveE:
			/*测试生活水阀*/
		  P_CLEAN_VALVE_ON;
      P_RO_BUMP_OFF;
//		  P_IN_VALVE_OFF;
//		  P_CTRL_UV_OFF;
		  P_WAST_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
      P_PURE_VALVE_OFF;      		
		break;
		case C_FacTest_Motor:
			/*测试泵*/
      P_RO_BUMP_ON;
//		  P_IN_VALVE_OFF;
//		  P_CTRL_UV_OFF;
		  P_WAST_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;
		break;		
		default:
			/*进水阀*/
//		  P_IN_VALVE_ON;
			P_RO_BUMP_OFF;
//			P_CTRL_UV_OFF;
			P_WAST_VALVE_OFF;
			P_GARRETNIGHT_VALVE_OFF;      
		break;
	}	
}