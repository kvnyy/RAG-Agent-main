/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: api_eep.h
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/26
Function 	: 数据存储处理
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _API_ISP_H_
#define _API_ISP_H_

/*include---------------------------------------------------*/
#include "..\MCU_DRV\inc\drv_eep.h"

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*define.typedef-------------------------------*/
/*标志位*/
enum{
	C_SHILDPROTECT_F = 0X01,   //屏蔽泵超时保护标志位
	C_FIRSTUSER_F = 0X02,      //首次使用标志位
	C_FORCLRD_F = 0X04,        //强制冲洗5分钟没完成标志位
	C_SHILDFREQONOFF_F = 0X08, //屏蔽泵频繁启停
  C_SHILDNOUSE_F = 0X10,     //屏蔽简易回流冲洗
  C_SHILDHOLYCLR_F = 0X20, //屏蔽回流冲洗
};
/*wiif冲洗状态标志位*/
enum{
	C_WIFI_FIRSTCLR = 0X01,  //WIFI首次冲洗标志位
	C_WIFI_CFRSTCLR = 0X02,  //WIFI中CF冲洗标志位
  C_WIFI_RORSTCLR = 0X04,  //WIFI中CF冲洗标志位  	
};

/*------存储地址------*/
enum{
	ADDRE_START1 = 0x00,		//00.STAR1_CODE
	
	ADDRE_FLAG,	//
	ADDRE_WIIF_FLAG,   //给wifi预留的存储字节
	ADDRE_F1_FLOW_H,	 //03.流量值.H计算
	ADDRE_F1_FLOW_L,   //04.流量值.L计算
	ADDRE_F2_FLOW_H,	 //05.流量值.H计算
	ADDRE_F2_FLOW_L,   //06.流量值.L计算	
//	ADDRE_F3_FLOW_H,	 //07.流量值.H计算
//	ADDRE_F3_FLOW_L,   //08.流量值.L计算
	ADDRE_F1_TIMER_H,	 //09.时间值.H计算
	ADDRE_F1_TIMER_L,  //10.时间值.L计算	
	ADDRE_F2_TIMER_H,	 //11.时间值.H计算
	ADDRE_F2_TIMER_L,  //12.时间值.L计算
//	ADDRE_F3_TIMER_H,	 //13.时间值.H计算
//	ADDRE_F3_TIMER_L,  //14.时间值.L计算
	
	ADDRE_TDSOUT_REF_H,  //15.出水TDS校准参数高
	ADDRE_TDSOUT_REF_L,  //16.出水TDS校准参数低
	ADDRE_TDSIN_REF_H,  //17.原水TDS校准参数高
	ADDRE_TDSIN_REF_L,  //18.原水TDS校准参数低	
	ADDRE_FORCETIME,      //19.强制冲洗时间存储
	ADDRE_FORCLRTIME,     //20.龙头冲洗时间存储
	ADDRE_TDSLAST_H,      //21.断电前的TDS值高存储
	ADDRE_TDSLAST_L,      //22.断电前的TDS值低存储	
	
	ADDRE_CHECKSUM,			//23
	ADDRE_START2,			//24.STAR2_CODE
	ADDRE_LEN			//25.无效.定义数组长度
};

#define EE_STAR1_CODE	0xAA		//协议数据固定码1
#define EE_STAR2_CODE	0x55		//协议数据固定码2

#define c_page     		0       		//存储的页数,BF7615只有第0页
#define EEPROM_FRAM_LEN		ADDRE_LEN		//数据帧长度.协议固定码1/data1/data2...datan/checksum/协议固定码2
#define EEPROM_FRAM_NUM_MAX	(1024/EEPROM_FRAM_LEN)	//1K.Flash按LEN长度划分成n个帧最大值

/*Global Variable-------------------------------------------*/
extern bit b_Eep_Erase_En;			//flag.erase eeprom
extern bit b_Data_Writer_En;			//flag.writer eeprom
extern xdata uint16_t Eep_Frame_num;		//帧块.编号

/*Function declare------------------------------------------*/
extern bit Eeprom_Frame_Read(uint8_t page,uint8_t *p_read_eep_data);	//Eeprom帧读取数据,并校验数据合法性
extern void Eeprom_Frame_Write(uint8_t *p_write_eep_data);		//Eeprom帧写入数据
extern void Eeprom_Writer_Protocol(uint8_t *p_write_eep_data);		//Eeprom写入数据处理

/*----------------------------------------------------------*/

#endif
                                                                                                                                                                                                        