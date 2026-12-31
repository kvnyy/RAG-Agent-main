/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2019
Compiler 	: Keil 5
File name	: time_base.h
Author	 	: 黄小岩
Version	 	: V0.1
Created Date	：2020/12/18
Function 	: 时间片运算函数.1ms
Description	: 回调函数TimeBase_ms_CallBack务必放在1ms时基中，延时函数方可使用
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _TIME_BASE_H_
#define _TIME_BASE_H_

/*include---------------------------------------------------*/
//#include <dataconfig.h>

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*define.typedef-------------------------------*/
/*------基准时间数据类型定义------*/
typedef unsigned char TimeBase_t;

/*------基准时间秒的数据结构------*/
typedef struct
{
	TimeBase_t First;		//第一次时间
	TimeBase_t Last;		//最后一次时间
}TimeDly_t;

/*Global Variable-------------------------------------------*/


/*Function declare------------------------------------------*/
void TimeBase_ms_CallBack(void);					//1ms基准时间回调函数
unsigned char TimeDly_ms(TimeDly_t *time, TimeBase_t DelayTime);	//延时时间计算

#endif
