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
#include "drv_gpio.h"
#include "app_work_statues.h"
#include "app_error_deal.h"
#include "api_hlpress_sw.h"
#include "api_uart_protocol.h"
#include "app_wifi_app.h"
#include "api_canane_wifi_protocol.h"
/*define---------------------------------------*/
#define C_MOTORWAITONTIME		(3)			// 等60ms后再开泵
#define C_MOTORWAITOFFTIME		(25)	  	// 等500ms后关闭电磁阀
/*globle variable------------------------------*/
WORK_STATUES_T g_State_Work = C_WorkState_WaterFull;		 // RO机工作状态
WORK_STATUES_T g_Cmd_Work = C_WorkState_WaterFull;      	 // RO机下发的工作状态指令

uint16_t g_FilterClrTimer = 0;       //水满冲洗
uint16_t g_Force_ClrTimer = C_PWON_CLRTime; //上电冲洗30S 执行位置: 313-318

//xdata uint16_t g_IDLdelay_Time = 0;       //待机寿命指示灯显示延时30S
/*globle bit------------------------------*/
volatile WORK_USR_FLAG_T g_work_usr_flag = {0x00};
volatile ALLOTHER_USR_FLAG_T g_allother_usr_flag = {0x00}; //

//bit g_f_10ms_timebase = 0;    //5ms的时基
//bit g_f_100ms_timebase = 0;   //100ms的时基
//bit g_f_1s_timebase = 0;      //1S时基

//bit g_f_pw_startwork = 0;      //上电延时开机
//bit g_f_factory_en = 0;        //进入厂测使能
/*private variable-----------------------------*/
static uint8_t s_WorkOnTimer_cnt = 0;		// 泵开的等待时间
static uint8_t s_WorkOffTimer_cnt = 0;		// 泵关的等待时间
static uint8_t s_WorkScan_20ms = 0;     	//20ms扫描一次工作状态

static uint16_t s_WorkWaterAddTime = 0;	 	//单位秒
static uint16_t s_SingleWaterTime = 0; 		//单次制水时间
static uint16_t s_WorkNouse_min = 0;    	//单位分
static uint8_t s_WorkNouse_1s = 0;      	//秒计时
//static xdata uint16_t s_HolidayNouseT_cnt = 0;  //首杯鲜活水计时
static uint8_t s_factory_time = 0;      	//厂测阀显示时间

//static uint8_t s_factory_time1 = 0;       //厂测阀显示时间
/*private bit---------------------------------*/
//bit f_HolidayNouse_5min = 0;   //制水之后5分钟计时标志 
//bit f_12h_holiday_en = 0;      //12小时回流冲洗计时使能


/*function declare-----------------------------*/
void Work_On(void);               //泵打开
void Work_Off(void);              //泵关闭
void Work_Stop(void);             //停机状态
void Work_Water(void);            //制水状态
void Work_ForceFClrD(void);       //开机冲洗，强制冲洗状态
void Work_RstFClrB(void);         //排水冲洗，制水优先
//void Work_ROFClrWarn(void);       //滤芯冲洗提醒
//void Work_HolidayClr(void);       //回流冲洗，制水优先
void Work_RoCmd(void);
void Factory_Work(void);          //厂测工作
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
		}
	}
	/*Ro膜强制冲洗时间*/
	if (g_Force_ClrTimer){
		if (g_State_Work == C_WorkState_ForceFClrD){
			g_Force_ClrTimer--;
		}
	}
	/*自清洁冲洗*/
	if (g_State_Work == C_WorkState_Water){
		/*累计制水时间*/
		s_WorkWaterAddTime++;
		/*单次制水时间*/
		s_SingleWaterTime++;
	}
	/*满水计时*/
	if (g_State_Work == C_WorkState_WaterFull)
	{
		s_WorkNouse_1s++;
	}

	/*泵连续运行计时*/
	if (g_work_usr_flag.bits.g_f_PUMB_on)
	{/*制水超时计时*/
		g_WaterTime_cnt++;		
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
		if ((g_Error_Flag & cf_Error_Work) || (!g_work_usr_flag.bits.g_f_pw_startwork))
		{//有故障或则还没有到开机时间 
			Work_Off();
			g_State_Work = C_WorkState_Stop; // 故障时停机		
		}
		else if (g_work_usr_flag.bits.g_f_factory_en)
		{//厂测阀测试
			Factory_Work();
		}
		else if (g_TestMode_Step == C_FacTest_TDSOUT)
		{
			Work_Water();
			g_State_Work = C_WorkState_Water;
		}
		// 修改 联网允许开机
		// else if ((!g_wifi_usr_falg.bits.b_wfcnn_ok) && (!g_allother_usr_flag.bits.g_f_wifinocnn_work))
		// {//没有联网成功，不允许开机
		// 	Work_Off();
		// 	g_State_Work = C_WorkState_Stop;			
		// }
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
				case C_WorkState_Water:
					Work_Water();
					break;
				default:
					Work_Off();
				  	g_State_Work = C_WorkState_WaterFull;
					break;
			}
		}
		/*断水阀控制*/
		if(g_Error_Flag & cf_Error3)
		{//漏水关断水阀
			P_BREAK_VALVE_OFF;			
		}
		else
		{//没有漏水打开断水阀
			P_BREAK_VALVE_ON;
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
//	if ((g_FilterAcc_CMD & C_Disp_AccTF) == C_Disp_AccTF){
//		/*产测板长按左键加右键3S*/
//		g_Force_ClrTimer = 0;
//		g_FilterClrTimer = 0;
//	}
	/*厂测按到UA的时候，直接屏蔽WiFi要等5min，避免产测程序不能用*/
	if (g_TestMode_Step == C_FacTest_UA)
	{//
		g_allother_usr_flag.bits.g_f_wifinocnn_work = 1;
	}
	/**/
	if (g_Force_ClrTimer > 0){
		/*强制RO膜冲洗*/
		g_Cmd_Work = C_WorkState_ForceFClrD;
		g_FilterClrTimer = 0;
	}
	else if (g_FilterClrTimer > 0){
		/*RO膜冲洗20S*/
		g_Cmd_Work = C_WorkState_RstFClrB;
	}
	else{
		/*制水*/
		g_Cmd_Work = C_WorkState_Water;
	}
	/*清泵超时计时时间*/
	if (!g_work_usr_flag.bits.g_f_PUMB_on)
	{//泵停止
		g_WaterTime_cnt = 0;
	}
	
	/*清待机冲洗时间*/
	if((g_State_Work >=C_WorkState_Water) && (g_State_Work <= C_WorkState_HolidayClr)){
		/*清待机计时*/
		s_WorkNouse_min = 0;
		s_WorkNouse_1s = 0;
//    if (g_State_Work == C_WorkState_Water)
//		{//制水
//			g_FilterClrTimer = 0;
//		}			
	}
	else if (g_State_Work == C_WorkState_WaterFull)
	{//满水
		if(s_SingleWaterTime) // 单次制水的时间累加, 只要是制水, 就会累加
		{// 有制水过
			if (s_SingleWaterTime >= C_SINGLEWATTIME) 
			{//制水超过30min
				s_SingleWaterTime = C_SINGLEWATTIME + 1;
				g_FilterClrTimer = C_Full_CLRTime; //18S冲洗
			}
			else
			{//制水小于30min
				g_FilterClrTimer = C_Full_CLR8s;  //8S冲洗
			}
			/*清单次制水时间*/
			s_SingleWaterTime = 0;
		}
	}
	
	/*冲洗动作判断*/
	if (s_WorkWaterAddTime >= C_WorkAddTime_2h)
	{/*累积制水*/
		s_WorkWaterAddTime = 0;
//		g_FilterClrTimer = C_WorkClrTimer_20s;
	}

	/*自清洁冲洗功能*/
	if (s_WorkNouse_1s >= 60)
	{//1min时基
		s_WorkNouse_1s = 0;
		s_WorkNouse_min++;
		if (s_WorkNouse_min >= C_WorkNouse_24h) // 24小时1440分钟
		{//24小时未制水，回流冲洗
			s_WorkNouse_min = 0;
			g_FilterClrTimer = C_Fresh_CLRTime; // 18S冲洗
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
	if(g_State_SW & WorkStateB0_SWHTAPHALL) 
	{// 高压开关或霍尔信号
		Work_On();
		P_FLUSH_VALVE_OFF;  //冲洗阀关闭
		g_State_Work = C_WorkState_Water;			
	}
	else
	{//没有高压开关信号	
		Work_Off();
		g_State_Work = C_WorkState_WaterFull;
	}	
}

/**
*@ Description:满水冲洗
* @param req - none
* @param ind - none
* @return none
*/
void Work_RstFClrB(void)
{
  if (g_State_SW & WorkStateB0_SWHTAPHALL)
	{//龙头霍尔信号
		g_FilterClrTimer = 0;
		Work_Water();
	}
	else
	{
		Work_On();
    P_FLUSH_VALVE_ON;
		g_State_Work = C_WorkState_RstFClrB;
	}
}
/**
*@ Description:开机冲洗
* @param req - none
* @param ind - none
* @return none
*/
void Work_ForceFClrD(void)
{
	Work_On();				// 泵打开
    P_FLUSH_VALVE_ON;		// 冲洗阀打开
	g_State_Work = C_WorkState_ForceFClrD;		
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
	s_WorkOnTimer_cnt++;
	if (s_WorkOnTimer_cnt >= C_MOTORWAITONTIME)
	{//延时开泵
		s_WorkOnTimer_cnt = C_MOTORWAITONTIME;
		P_RO_BUMP_ON;
		g_work_usr_flag.bits.g_f_PUMB_on = 1;
	}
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
	g_work_usr_flag.bits.g_f_PUMB_on = 0;
	s_WorkOnTimer_cnt = 0;
	s_WorkOffTimer_cnt++;
	if (s_WorkOffTimer_cnt >= C_MOTORWAITOFFTIME)
	{//延时关阀
		s_WorkOffTimer_cnt = C_MOTORWAITOFFTIME;
    	P_FLUSH_VALVE_OFF;
	}
}

/*
*@description:厂测
*@param:none
*@param:none
*@return:none
};*/
void Factory_Work(void)
{//厂测阀动作
	if ((g_State_SW & WorkStateB0_SWH) &&(g_State_SW & WorkStateB0_SWL))
	{//高压开关
		s_factory_time++;
		if (s_factory_time <= 50)
		{//1S切换
			P_RO_BUMP_ON;
			P_FLUSH_VALVE_OFF;
			
		}
		else if(s_factory_time <= 100)
		{
			P_RO_BUMP_OFF;
			P_FLUSH_VALVE_ON;
			
		}
		else
		{
			s_factory_time = 0;
		}
	}
	else
	{//高压开关断开
		P_RO_BUMP_OFF;
		P_FLUSH_VALVE_OFF;                                
	}

	
}
/*
*@description:厂测板手动控制电磁阀
*@param:none
*@param:none
*@return:none
};
*/
//void WorkHandle_Control(uint8_t fact_step)
//{
//	switch (fact_step){
//		case C_FacTest_ValveIN:
//			/*进水阀*/
//		  P_IN_VALVE_ON;
//			P_RO_BUMP_OFF;
//			P_CTRL_UV_OFF;
//			P_WAST_VALVE_OFF;
//			P_GARRETNIGHT_VALVE_OFF;		  
//		break;
//		case C_FacTest_ValveOut:
//			/*废水阀*/
//		  P_WAST_VALVE_ON;
//			P_RO_BUMP_OFF;
//			P_GARRETNIGHT_VALVE_OFF;
//		  P_CTRL_UV_OFF;
//		  P_IN_VALVE_OFF;
//		break;
//		case C_FacTest_ValveWa:
//			/*UV灯*/
//		  P_CTRL_UV_ON;
//			P_RO_BUMP_OFF;
//			P_WAST_VALVE_OFF;
//			P_GARRETNIGHT_VALVE_OFF;
//		  P_IN_VALVE_OFF;		  
//		break;
//		case C_FacTest_ValveD:
//			/*测试回流阀*/
//      P_GARRETNIGHT_VALVE_ON;
//		  P_IN_VALVE_OFF;
//      P_RO_BUMP_OFF;
//		  P_CTRL_UV_OFF;
//		  P_WAST_VALVE_OFF;
//		break;
//		case C_FacTest_ValveE:
//			/*测试泵*/
//      P_RO_BUMP_ON;
//		  P_IN_VALVE_OFF;
//		  P_CTRL_UV_OFF;
//		  P_WAST_VALVE_OFF;
//			P_GARRETNIGHT_VALVE_OFF;		
//		break;
//		case C_FacTest_Motor:
//			/*测试泵*/
//      P_RO_BUMP_ON;
//		  P_IN_VALVE_OFF;
//		  P_CTRL_UV_OFF;
//		  P_WAST_VALVE_OFF;
//			P_GARRETNIGHT_VALVE_OFF;
//		break;		
//		default:
//			/*进水阀*/
//		  P_IN_VALVE_ON;
//			P_RO_BUMP_OFF;
//			P_CTRL_UV_OFF;
//			P_WAST_VALVE_OFF;
//			P_GARRETNIGHT_VALVE_OFF;      
//		break;
//	}	
//}


