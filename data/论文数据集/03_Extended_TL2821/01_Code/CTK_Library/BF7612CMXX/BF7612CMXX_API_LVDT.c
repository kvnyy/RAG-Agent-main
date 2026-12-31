#include ".\CTK_Library\Config.h"

	
#if	VolDet_EN
bit Low_Volotage_Flag = 0;
bit Low_Volotage_Flag_First = 0;
uint Low_Volotage_Flag_Count = 0;
#endif

#if ((VolDet_EN == 1))

//-----------------------------------------------------------------//
//函数名称： void LVDT_Init(void)
//函数功能： 降压升压检测初始化
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
#if ((VolDet_EN == 1))
void LVDT_Init(void)
{
	EA = 0;//关总中断；
	LVDT_IP_SET;//设置降压升压检中断优级为高，根据实际应运设置优先级
	LVDT_INT_FLAG_CLR;//清除低电压检测中断标志位
	LVDT_INT_DOWN_FLAG_CLR;//清除电压下降中断标志位	
	LVDT_INT_UP_FLAG_CLR;//清除电压上升中断标志位LVDT_ON;//开启低电压检测模块
	LVDT_ON;//开启降压升压检模块
	V_LVDT_SET(1);//设置低电压升检测点:(0-2.4V)-(1-3.0V)-(2-3.6V)-(3-4.2V)
	LVDT_IE_SET;//使能降压升压检中断
	EA = 1;//开总中断	   
}
#endif
//-----------------------------------------------------------------//
//函数名称： void LVDT_ISR() interrupt 15
//函数功能： 降压升压检测中断
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//	
void LVDT_ISR() interrupt 15
{	
	LVDT_INT_FLAG_CLR;//清除降压升压中断标志位
	if(INT_POBO_STAT&0x01)
	{
		LVDT_INT_DOWN_FLAG_CLR;//清除电压下降中断标志位	
	}
	if(INT_POBO_STAT&0x02)
	{
		LVDT_INT_UP_FLAG_CLR;//清除电压上升中断标志位	
	}
		
}
	 
#endif
