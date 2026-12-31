/*************************************************
Copyright: chipsun 2020
File name: tds_drv.h
Author: 
Version: V00
Description:


Others:
Log:20200611 初版
*************************************************/
#ifndef TDS_CAPTURE_H
#define TDS_CAPTURE_H
/**/
#include "..\USER_HALL\inc\api_adctds.h"

/*-----------const------------------------------*/
//#define TDS_IN_EN  1    //使能原水TDS

/*-----------读取得TDS值------------------------*/
typedef struct
{
  uint16_t TDS_Value;
	
  uint16_t Temperature;
}TDS_Param_t; 

/*----------TDS出错标志-------------------------*/
typedef enum
{
  NORMAL	=  0x00U,   
  FAULT		=  0x01U   	
}TDS_FaultStatus_t;
/*
*@description:返回TDS值的状态
*@param:none
*@return:TDS模块的状态，用于外部判断TDS是否故障
				typedef enum
				{
					NORMAL	=  0x00U,   
					FAULT		=  0x01U   	
				}TDS_FaultStatus_t;
*/
TDS_FaultStatus_t Get_TDS_Statues(uint8_t channel);

/*----------User function----------------------*/
/*
*@description:读出TDS的校准参数值
*@param:channel 
				0:代表进水通道
        1:代表出水通道
*@return:返回校准参数值
};
*/
uint16_t Get_TDS_CheckValue(uint8_t channel);

/*
*@description:写入TDS的校准参数值
*@param:channel
 				0:代表进水通道
        1:代表出水通道       
*@param:CheckValue
				写入的校准值
*@return:none
};
*/
void Write_TDS_CheckValue(uint8_t channel, uint16_t CheckValue);


/*
*@description:返回TDS的各个参数值,进水和出水TDS值，进水和出水温度值
*@param:channel 
				0:代表进水通道
        1:代表出水通道
*@return:需要的TDS参数值
*/
TDS_Param_t Get_TDS_Parameters (uint8_t channel);

/*
*@description:TDS值的处理函数,放在主函数里面循环
*@param:none
*@return:none
};
*/
void TDS_Capture_Mainloop(void);






#endif

