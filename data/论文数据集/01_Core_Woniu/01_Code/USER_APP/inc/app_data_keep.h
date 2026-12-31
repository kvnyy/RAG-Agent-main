/**************************************************************************
Copyright	: 
File name	: app_data_keep.h
Author	 	: 
Version	 	: V0.1
Created Date	：2023/11/16
Function 	: 数据保存
Description	: 存储需要掉电记忆的数据.
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _APP_DATA_KEEP_H_
#define _APP_DATA_KEEP_H_

#ifdef __cplusplus
extern "C" {
#endif

/*include---------------------------------------------------*/
#include "api_eep.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*存储标志位*/
/*Global Variable-------------------------------------------*/
extern uint8_t g_FlagData_EE;        //存储标志位

extern uint16_t g_TDSOut_Ref_EE;    //出水TDS校准参数，存储
extern uint16_t g_TDSIn_Ref_EE;    //进水TDS校准参数，存储
/*Function declare------------------------------------------*/
extern void Data_save_mainloop(void);			//数据保存.任务扫描
extern void Data_read_init(void);			    //数据读取及初始化

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif
