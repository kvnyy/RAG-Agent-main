/*************************************************
Copyright: chipsun 2020
File name: bump_io.h
Author: 
Version: V00
Description:RO泵和阀IO口的初始化

Others:
Log:20200611 初版
*************************************************/
#ifndef VALVE_IO_H
#define VALVE_IO_H

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*define----------------------------------------------------*/
/*泵和电磁阀*/
//#define P_DRAIN_VALVE PA0
//#define P_DRAIN_VALVE_ON (PA0 = 1)        //排水阀开
//#define P_DRAIN_VALVE_OFF (PA0 = 0)       //排水阀关
//#define P_VALVE_DRAIN_BIT	BIT0					  //排水阀口

//#define P_IN_VALVE PB0
//#define P_IN_VALVE_ON (PB0 = 1)           //进水阀开
//#define P_IN_VALVE_OFF (PB0 = 0)          //进水阀关
//#define P_VALVE_IN_BIT	BIT0              //进水阀口

#define P_CLEAN_VALVE PB6                   //净水出水阀
#define P_CLEAN_VALVE_ON  (P_CLEAN_VALVE = 1) //净水出水阀开
#define P_CLEAN_VALVE_OFF  (P_CLEAN_VALVE = 0) //净水出水阀关
#define P_CLEAN_VALVE_BIT  BIT6               //净水阀口

#define P_PURE_VALVE PB7                   //纯水出水阀
#define P_PURE_VALVE_ON  (P_PURE_VALVE = 1) //纯水出水阀开
#define P_PURE_VALVE_OFF  (P_PURE_VALVE = 0) //纯水出水阀关
#define P_PURE_VALVE_BIT  BIT7               //纯水阀口

#define P_WAST_VALVE PA1
#define P_WAST_VALVE_ON (P_WAST_VALVE = 1)         //废水阀开
#define P_WAST_VALVE_OFF (P_WAST_VALVE = 0)        //废水阀关
#define P_VALVE_WAST_BIT	BIT1            //进水阀口

#define P_GARRETNIGHT_VALVE PA2
#define P_GARRETNIGHT_VALVE_ON (P_GARRETNIGHT_VALVE = 1)  //回流阀开
#define P_GARRETNIGHT_VALVE_OFF (P_GARRETNIGHT_VALVE = 0) //回流阀关
#define P_VALVE_GAR_BIT	BIT2							      //回流阀口

#define P_RO_BUMP PB5                           //泵
#define P_RO_BUMP_ON (P_RO_BUMP = 1)            //泵开启
#define P_RO_BUMP_OFF (P_RO_BUMP = 0)           //泵关闭
#define P_VALVE_BUMP_BIT	BIT5                  //泵口

//#define P_CTRL_UV PB3                     //UV灯
//#define P_CTRL_UV_ON (PB3 = 1)            //UV灯启
//#define P_CTRL_UV_OFF (PB3 = 0)           //UV灯闭
//#define P_CTRL_UV_BIT	BIT3                //UV灯口

/*function--------------------------------------------------*/
void bump_io_init(void);


#endif

