/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: app_data_keep.h
Author	 	: 黄小岩
Version	 	: V0.1
Created Date	：2020/12/28
Function 	: 数据保存
Description	: 存储需要掉电记忆的数据.
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _APP_DATA_KEEP_H_
#define _APP_DATA_KEEP_H_

/*include---------------------------------------------------*/
#include "..\USER_HALL\inc\api_eep.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*存储标志位*/
#define F_LACKSALT_EE   0X01          //缺盐存储标志位
/*Global Variable-------------------------------------------*/
extern xdata uint8_t g_FlagData_EE;        //存储标志位

extern xdata uint16_t g_TDSOut_Ref_EE;    //出水TDS校准参数，存储
extern xdata uint16_t g_TDSIn_Ref_EE;    //进水TDS校准参数，存储
/*Function declare------------------------------------------*/
extern void Data_save_mainloop(void);			//数据保存.任务扫描
extern void Data_read_init(void);			//数据读取及初始化

/*----------------------------------------------------------*/

#endif
