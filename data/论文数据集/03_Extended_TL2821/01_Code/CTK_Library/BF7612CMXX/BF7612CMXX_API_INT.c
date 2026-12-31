#include ".\CTK_Library\Config.h"


//-----------------------------------------------------------------//
//函数名称： void ExtInt0_Init(uchar TriggerMode)
//函数功能： 外部中断0初始化
//输入参数：
//外部中断0触发方式选择，uchar TriggerMode
//			 TriggerMode = 0，触发方式为下降沿触发
//			 TriggerMode = 1，触发方式为上升沿触发
//			 TriggerMode = 2，触发方式为双边沿触发 
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------// 
#if ExtInt0_EN
#pragma message "编译，void ExtInt0_Init(uchar TriggerMode)函数"
void ExtInt0_Init(uchar TriggerMode)
{

	EA = 0;//关总中断；

	INT0_FUN_SET(1)//0选择为IO口功能，1选择为INT中断功能
	INT0_IP_SET;//设置IN0中断优级为高
	INT0_INT_FLAG_CLR;//清除INT0中断标志，根据实际应运设置优先级
	
	switch(TriggerMode)
	{
		case 0:	
								
			EXT_INT_CON |= 0X01;	//设置为下降沿触发 
			
		break;

		case 1:						
			EXT_INT_CON &= ~0X01;	
			EXT_INT_CON |= 0X02;  	//设置为上升沿触发
		break;
							 
		case 2:						
			EXT_INT_CON |= 0X03;	//设置为双边沿触发
		
		break;
							

		default:
			EXT_INT_CON |= 0X01;	//设置为下降沿触发
		break;	
	}
	INT0_IE_SET;//使能外部INT0中断 
	EA = 1;//开总中断	
}
//-----------------------------------------------------------------//
//函数名称： void Ext0_ISR() interrupt 0
//函数功能： 外部中断0中断子函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------// 
void Ext0_ISR() interrupt 0 
{
	
	INT0_INT_FLAG_CLR;//清除INT0中断标志
	

} 
#endif

//-----------------------------------------------------------------//
//函数名称： void ExtInt1_Init(uchar TriggerMode)
//函数功能： 外部中断1初始化
//输入参数： 
//外部中断1触发方式选择，uchar TriggerMode
//			 TriggerMode = 0，触发方式为下降沿触发
//			 TriggerMode = 1，触发方式为上升沿触发
//			 TriggerMode = 2，触发方式为双边沿触发 
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------// 
#if ExtInt1_EN
#pragma message "编译，void ExtInt1_Init(uchar TriggerMode)函数"
void ExtInt1_Init(uchar TriggerMode)
{
	EA = 0;//关总中断；
	INT1_FUN_SET(1)//0选择为IO口功能，1选择为INT中断功能
	INT1_INT_FLAG_CLR;//清除INT1中断标志
	INT1_IP_SET;//设置INT1中断优级为高，根据实际应运设置优先级
	switch(TriggerMode)
	{
		case 0:	
								
			EXT_INT_CON |= 0X04;	//设置为下降沿触发 
			
		break;

		case 1:						
			EXT_INT_CON &= ~0X04;	
			EXT_INT_CON |= 0X08;  	//设置为上升沿触发
		break;
							 
		case 2:						
			EXT_INT_CON |= 0X0C;	//设置为双边沿触发
		
		break;
							

		default:
			EXT_INT_CON |= 0X04;	//设置为下降沿触发
		break;	
	}
	INT1_IE_SET;//使能外部INT1中断 
	EA = 1;//开总中断	
}
//-----------------------------------------------------------------//
//函数名称： void Ext1_ISR() interrupt 2
//函数功能： 外部中断1中断子函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------// 
void Ext1_ISR() interrupt 2 
{
	
	INT1_INT_FLAG_CLR;//清除INT1中断标志
	
	
}
#endif


//-----------------------------------------------------------------//
//函数名称： void ExtInt2_Init(uchar TriggerMode)
//函数功能： 外部中断2初始化
//输入参数： 
//外部中断1触发方式选择，uchar TriggerMode
//			 TriggerMode = 0，触发方式为下降沿触发
//			 TriggerMode = 1，触发方式为上升沿触发
//			 TriggerMode = 2，触发方式为双边沿触发
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------// 
#if ExtInt2_EN
#pragma message "编译，void ExtInt2_Init(uchar TriggerMode)函数"
void ExtInt2_Init(uchar TriggerMode)
{
	EA = 0;//关总中断；
	INT2_FUN_SET(1)//0选择为IO口功能，1选择为INT中断功能
	INT2_INT_FLAG_CLR;//清除INT2中断标志
	INT2_IP_SET;//设置INT2中断优级为高，根据实际应运设置优先级
	switch(TriggerMode)
	{
		case 0:	
								
			EXT_INT_CON |= 0X10;	//设置为下降沿触发 
			
		break;

		case 1:						
			EXT_INT_CON &= ~0X10;	
			EXT_INT_CON |= 0X20;  	//设置为上升沿触发
		break;
							 
		case 2:						
			EXT_INT_CON |= 0X30;	//设置为双边沿触发
		
		break;
							

		default:
			EXT_INT_CON |= 0X10;	//设置为下降沿触发
		break;	
	}
	INT2_IE_SET;//使能外部INT2中断 
	EA = 1;//开总中断	
}
//-----------------------------------------------------------------//
//函数名称： void Ext2_ISR() interrupt 9
//函数功能： 外部中断2中断子函数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------// 
void Ext2_ISR() interrupt 9 
{
	INT2_INT_FLAG_CLR;//清除INT2中断标志	
}
#endif
