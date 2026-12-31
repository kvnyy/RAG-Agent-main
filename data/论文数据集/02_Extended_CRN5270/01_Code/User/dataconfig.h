/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: dataconfig.h
Author	 	: 黄小岩
Version	 	: V0.4
Created Date	：2021/02/25
Description	: 常用常量的定义
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2020/11/11 (黄小岩)
1.初始模板版本创建

Update List:	V0.1 2020/12/17 (黄小岩)
1.新增: TRUE,FALSE,OPEN,FALSE

Update List:	V0.2 2020/12/18 (黄小岩)
1.更新模板格式

Update List:	V0.3 2021/02/03 (黄小岩)
1.增加产品型号、规格定义--Model&Spec
2.增加快速测试模式定义--Test Mode

Update List:	V0.4 2021/02/25 (黄小岩)
1.定义看门狗清零
2.定义总中断开/关
**------------------------------------------------------------------------*/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _DATA_CONFIG_H_
#define _DATA_CONFIG_H_

/*include---------------------------------------------------*/
#include "BF7615CMXX_XXXX.H"		//包含所使用MCU头文件
#include <BF7615CM_2BusRegister.h>				//访问2级总线寄存器
#include <BF7615CM_MCUCfgPara.h>				//访问一些通用模块的配置参数
//#include "intrins.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*------Byte:bit0~bit7------*/
#define BIT0	0x01
#define BIT1	0x02
#define BIT2	0x04
#define BIT3	0x08
#define BIT4	0x10
#define BIT5	0x20
#define BIT6	0x40
#define BIT7	0x80

/*------Logic------*/
#ifndef TRUE
#define TRUE	1
#endif

#ifndef FALSE
#define FALSE	0
#endif

#ifndef OPEN
#define OPEN	1
#endif

#ifndef CLOSE
#define CLOSE	0
#endif

/*------Test Mode define------*/
#define FASTTEST_MODE_EN	FALSE		//快速测试使能

/*------Common command definition------*/
#define	WDT_RESET()		(WDT_CTRL = 0x07)	//clear watch dog timer

#define IRQ_GLOBAL_ENABLE()	(EA = 1)		//Enable global interrupts
#define IRQ_GLOBAL_DISABLE()	(EA = 0)		//Disable global interrupts

/*----------------------------------------------------------*/

#endif
