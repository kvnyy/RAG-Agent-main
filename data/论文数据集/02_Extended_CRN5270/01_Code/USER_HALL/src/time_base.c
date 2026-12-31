/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2019
Compiler 	: Keil 5
File name	: time_base.c
Author	 	: 黄小岩
Version	 	: V0.1
Created Date	：2020/12/18
Function 	: 时间片运算函数.1ms
Description	: 回调函数TimeBase_ms_CallBack务必放在1ms时基中，延时函数方可使用
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2019/01/01 (***)
1.初始模板版本创建

Update List:	V0.1 2020/12/18 (黄小岩)
1.更新模板格式
**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "..\USER_HALL\inc\time_base.h"

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
#define TIME_BASE_MAX	255	//基准时间数据类型最大值

/*Global Variable-------------------------------------------*/
TimeBase_t TimeBase_ms;		//计数器

/*Private Variable------------------------------------------*/

/*Function declare------------------------------------------*/

/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: TimeDly_ms
*@Description	: 任务队列延时时间计算
*@param in	: *time,DelayTime
*@param		: [*time]:指向延时数据结构的指针;[DelayTime]:延时时间长度.
*@return	: ture-延时时间到;false-延时时间未到
*/
//==============================================================================//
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
//==============================================================================//
/*
*@Function	: TimeBase_ms_CallBack
*@Description	: 1ms基准时间回调函数
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void TimeBase_ms_CallBack(void)
{
    TimeBase_ms ++;
}

/*----------End of program code----------*/
