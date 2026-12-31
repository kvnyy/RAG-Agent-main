//*****************************************************************************************************************
//  * @file    time_base.c
//  * @attention
//  * (c)Copyright  chipsum CO.,Ltd 2019
//  * ALL RIGHTS RESERVED
//  * Discribe: 
//  *
//  * Author  : 
//  * Compiler: Keil 5
//  * Update List:
//  *
//***************************************************************************************************************** 
//#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*****************************************************************************************************************
TimeBase_t TimeBase_ms;

bit F_TIME_10MS;
bit F_1Second;

//*****************************************************************************************************************
//  * Function       : TimeBase_ms_CallBack
//  * Description    : 1ms基准时间回调函数  
//  * Arguments      : none
//  * Return         : none
//*****************************************************************************************************************
void TimeBase_ms_CallBack(void)
{
    TimeBase_ms++;
}

//*****************************************************************************************************************
//  * Function       : TimeDly_ms
//  * Description    : 延时   
//  * Arguments      : [in] 指向延时数据结构的指针
//  *                : [in] DelayTime 延时时间  
//  * Return         : false 延时时间未到
//  *                : ture 延时时间到	
//*****************************************************************************************************************
unsigned char TimeDly_ms(TimeDly_t *time, TimeBase_t DelayTime)
{
	TimeBase_t Interval;	

  time->Last = TimeBase_ms;
    
	if(time->Last >= time->First)
	{
		Interval = time->Last - time->First;
	}
	else
	{
		Interval = (TIME_BASE_MAX - time->First) + time->Last;			
	}

	if(Interval >= DelayTime)
	{
		time->First = TimeBase_ms;					
		return(1);
	}
	else
	{
		return(0);					
	}		
}

//*********************************************************************************************************************************************	
//[1ms延时函数]  
//*********************************************************************************************************************************************	
void Delay1ms(unsigned int a)		//定义a为形式参数;在调用本函数时提供具体数据,如:delay30ms(5)表示要定时30ms*5=150ms	[系统频率变更需修改的位置]
{
	unsigned int i;

	while(a)				//while( )循环结构;这里a>0才进入循环体;当a=0时条件不成立,无执行语句,延时结束	
	{
		for(i=0;i<300;i++)
		{
			wdtc(); 		//清除看门狗计数器,若没产生复位的话,说明看门狗的计时时间超过以上的延时30ms
			
		}
		a--;				//递减
		
	}
}


