/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: app_data_keep.c
Author	 	: 
Version	 	: V0.2
Created Date	：2021/02/27
Function 	: 数据保存
Description	: 存储数据处理.内部eepromm.存储需掉电记忆数据
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "..\USER_APP\inc\app_data_keep.h"
#include "..\USER_APP\inc\app_filter_deal.h"
#include "..\USER_APP\inc\app_tds_capture.h"
#include "..\USER_APP\inc\app_work_statues.h"
#include "..\USER_APP\Inc\app_tds_cal.h"
#include "..\USER_APP\inc\app_key_deal.h"
#include "..\USER_APP\inc\app_wifi_app.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
#define EEPROM_MAINLOOP_TIME_MS    (20)                //周期.20ms

/*Global Variable-------------------------------------------*/
xdata uint8_t g_FlagData_EE = 0;      //存储标志位
xdata uint16_t g_TDSOut_Ref_EE = 0;   //出水TDS校准参数，存储
xdata uint16_t g_TDSIn_Ref_EE = 0;    //进水TDS校准参数，存储
/*Private Variable------------------------------------------*/
//static xdata TimeDly_t s_eeprom_TimeDly;			//数据保存.计数器
static xdata uint8_t s_eepromdata_buf[ADDRE_LEN] = {0};		//数据保存.eeprom data array
static xdata uint8_t s_eepromdata_deal[ADDRE_LEN] = {0}; //处理数据得到的值
static xdata uint16_t s_eeprom_buf1;  //计算的中间变量
/*Function declare------------------------------------------*/
void Data_deal(void);		//数据处理
void Data_move(void);   //搬运数据         
/*Function--------------------------------------------------*/
/*----------Start of program code----------*/

//==============================================================================//
/*
*@Function	: Data_save_mainloop
*@Description	: 数据保存.任务扫描
*@Detailed	: 存储需要掉电记忆的数据
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void Data_save_mainloop(void)
{
	/*20ms时基*/
	Data_deal();	//数据处理
	if (b_Data_Writer_En == 1)
	{	/*写数据*/
		Data_move();			
		Eeprom_Writer_Protocol(s_eepromdata_buf);	//write data
		b_Data_Writer_En = 0;
	}
}
//==============================================================================//
/*
*@Function	: Data_read_init
*@Description	: 数据读取及初始化
*@param in	: none
*@param		: none
*@return	: none
*/
//==============================================================================//
void Data_read_init(void)
{
	if (Eeprom_Frame_Read(c_page,s_eepromdata_buf) == 0)		//无效
	{
		/*读取块失败*/ //-->赋初值
    g_F1.flow = 0;
		g_F2.flow = 0;
//		g_F3.flow = 0;
		g_F1_FlowAcc = 0;
		g_F2_FlowAcc = 0;
//		g_F3_FlowAcc = 0;
		
    g_F1.time_h = 0;
		g_F2.time_h = 0;
//		g_F3.time_h = 0;		 

		g_TDSOut_Ref_EE = 2100;
		g_TDSIn_Ref_EE = 2100;
		g_Force_ClrTimer = C_WorkForceCLrT_1min;
    g_FClrWarnTimer = C_WorkWarnClrT_30min;
    /*上报WiFi首次冲洗标志位*/		
    g_WIFIFLASH_f.bits.b_flash_first = 1;
		    		
		b_Data_Writer_En = 1;		//writer eeprom
		b_Eep_Erase_En = 1;		//erase eeprom
		Eep_Frame_num = 0;		//frame.num.clr    		
	}
	else		//有效
	{
		/*读取数据成功，数据传递*/
    if (s_eepromdata_buf[ADDRE_FLAG] & C_SHILDPROTECT_F)
		{/*屏蔽泵超时*/
			g_KeyType |= SHIELDPROTECT_OK;
		}			
		
		/*频繁启停模式*/
		if (s_eepromdata_buf[ADDRE_FLAG] & C_SHILDFREQONOFF_F)
		{//
			g_KeyType |= SHIELDFREQONOFF_OK;
		}
		
		/*屏蔽鲜活水冲洗开关*/
		if (s_eepromdata_buf[ADDRE_FLAG] & C_SHILDHOLYCLR_F)
		{
			g_KeyType |= SHIELDHOLYCLR_OK;
		}		
		
		/*屏蔽简易回流功能*/
		if (s_eepromdata_buf[ADDRE_FLAG] & C_SHILDNOUSE_F)
		{
			g_KeyType |= SHIELDNOUSERCLR_OK;
		}			
		
		/*存储WiFi的标志位*/
		if (s_eepromdata_buf[ADDRE_WIIF_FLAG] & C_WIFI_FIRSTCLR)
		{//WiFi首次冲洗标志
			g_WIFIFLASH_f.bits.b_flash_first = 1;
		}
		
		if (s_eepromdata_buf[ADDRE_WIIF_FLAG] & C_WIFI_CFRSTCLR)
		{//WiFi的CF冲洗标志
			g_WIFIFLASH_f.bits.b_flash_pccclr = 1;
		}	

 		if (s_eepromdata_buf[ADDRE_WIIF_FLAG] & C_WIFI_RORSTCLR)
		{//WiFi的RO冲洗标志
			g_WIFIFLASH_f.bits.b_flash_roclr = 1;
		}   		
		
		g_F1.flow = (uint16_t)s_eepromdata_buf[ADDRE_F1_FLOW_H];
		g_F1.flow <<= 8;
		g_F1.flow += s_eepromdata_buf[ADDRE_F1_FLOW_L];
		g_F1_FlowAcc = (uint32_t)(g_F1.flow);
		g_F1_FlowAcc *= 10;
		
		g_F2.flow = (uint16_t)s_eepromdata_buf[ADDRE_F2_FLOW_H];
		g_F2.flow <<= 8;
		g_F2.flow += s_eepromdata_buf[ADDRE_F2_FLOW_L];
    g_F2_FlowAcc = (uint32_t)(g_F2.flow);
		g_F2_FlowAcc *= 10;
		
//		g_F3.flow = (uint16_t)s_eepromdata_buf[ADDRE_F3_FLOW_H];
//		g_F3.flow <<= 8;
//		g_F3.flow += s_eepromdata_buf[ADDRE_F3_FLOW_L];
//    g_F3_FlowAcc = (uint32_t)(g_F3.flow);
//    g_F3_FlowAcc *= 10;
		
		g_F1.time_h = (uint16_t)s_eepromdata_buf[ADDRE_F1_TIMER_H];
		g_F1.time_h <<= 8;
		g_F1.time_h += s_eepromdata_buf[ADDRE_F1_TIMER_L];
		
		g_F2.time_h = (uint16_t)s_eepromdata_buf[ADDRE_F2_TIMER_H];
		g_F2.time_h <<= 8;
		g_F2.time_h += s_eepromdata_buf[ADDRE_F2_TIMER_L];

//		g_F3.time_h = (uint16_t)s_eepromdata_buf[ADDRE_F3_TIMER_H];
//		g_F3.time_h <<= 8;
//		g_F3.time_h += s_eepromdata_buf[ADDRE_F3_TIMER_L];		
    g_TDSIn_Ref_EE = (uint16_t)s_eepromdata_buf[ADDRE_TDSIN_REF_H];
    g_TDSIn_Ref_EE <<= 8;
		g_TDSIn_Ref_EE += s_eepromdata_buf[ADDRE_TDSIN_REF_L];
		Write_TDS_CheckValue(0,g_TDSIn_Ref_EE);

    g_TDSOut_Ref_EE = (uint16_t)s_eepromdata_buf[ADDRE_TDSOUT_REF_H];
    g_TDSOut_Ref_EE <<= 8;
		g_TDSOut_Ref_EE += s_eepromdata_buf[ADDRE_TDSOUT_REF_L];
		Write_TDS_CheckValue(1,g_TDSOut_Ref_EE);
		
    g_FClrWarnTimer = (uint16_t)s_eepromdata_buf[ADDRE_FORCLRTIME];
    g_FClrWarnTimer *= 60;
    
		if (g_FClrWarnTimer >= C_WorkWarnClrT_30min)
		{//限制值
			g_FClrWarnTimer = C_WorkWarnClrT_30min;
		}	

    g_Force_ClrTimer = (uint16_t)s_eepromdata_buf[ADDRE_FORCETIME];
    g_Force_ClrTimer *= 60;
    
		if (g_Force_ClrTimer >= C_WorkForceCLrT_1min)
		{//限制值
			g_Force_ClrTimer = C_WorkForceCLrT_1min;
		}

		g_TDSOUT_Last = (uint16_t)s_eepromdata_buf[ADDRE_TDSLAST_H];
		g_TDSOUT_Last <<= 8;
		g_TDSOUT_Last += s_eepromdata_buf[ADDRE_TDSLAST_L];
		g_TdsOutLast_dis = g_TDSOUT_Last;		
//    g_TDSIn_Ref_EE = (uint16_t)s_eepromdata_buf[ADDRE_TDSIN_REF_H];
//    g_TDSIn_Ref_EE <<= 8;
//		g_TDSIn_Ref_EE += s_eepromdata_buf[ADDRE_TDSIN_REF_L];
//    Write_TDS_CheckValue(0,g_TDSIn_Ref_EE);			
	}
}
//------------------------------------------------------------------------------//
/*
*@Function	: Data_deal
*@Description	: 数据处理函数
*@param in	: none
*@param		: none
*@return	: none
*/
//------------------------------------------------------------------------------//
void Data_deal(void)
{
	/*屏蔽泵超时*/
	s_eepromdata_deal[ADDRE_FLAG] = 0;
	if (g_KeyType & SHIELDPROTECT_OK)
	{
		s_eepromdata_deal[ADDRE_FLAG] |= C_SHILDPROTECT_F;
	}

	/*频繁启停模式*/
	if (g_KeyType & SHIELDFREQONOFF_OK)
	{
		s_eepromdata_deal[ADDRE_FLAG] |= C_SHILDFREQONOFF_F;
	}		

	/*屏蔽鲜活水冲洗开关*/
	
	if (g_KeyType & SHIELDHOLYCLR_OK)
	{
		s_eepromdata_deal[ADDRE_FLAG] |= C_SHILDHOLYCLR_F;
	}	

	/*屏蔽简易回流功能*/
	if (g_KeyType & SHIELDNOUSERCLR_OK)
	{
		s_eepromdata_deal[ADDRE_FLAG] |= C_SHILDNOUSE_F;
	}	
  	
	/*wifi标志位*/
	s_eepromdata_deal[ADDRE_WIIF_FLAG] = 0;
	if (g_WIFIFLASH_f.bits.b_flash_first)
	{//WiFi首次冲洗标志
		s_eepromdata_deal[ADDRE_WIIF_FLAG] |= C_WIFI_FIRSTCLR;
	}
	
	if (g_WIFIFLASH_f.bits.b_flash_pccclr)
	{//WiFi的CF冲洗标志
		s_eepromdata_deal[ADDRE_WIIF_FLAG] |= C_WIFI_CFRSTCLR;
	}	

	if (g_WIFIFLASH_f.bits.b_flash_roclr)
	{//WiFi的RO冲洗标志
		s_eepromdata_deal[ADDRE_WIIF_FLAG] |= C_WIFI_RORSTCLR;
	}	
	
	s_eepromdata_deal[ADDRE_F1_FLOW_H] = (uint8_t)(g_F1.flow >> 8);
  s_eepromdata_deal[ADDRE_F1_FLOW_L] = (uint8_t)g_F1.flow;
	s_eepromdata_deal[ADDRE_F2_FLOW_H] = (uint8_t)(g_F2.flow >> 8);
  s_eepromdata_deal[ADDRE_F2_FLOW_L] = (uint8_t)g_F2.flow;
//	s_eepromdata_deal[ADDRE_F3_FLOW_H] = (uint8_t)(g_F3.flow >> 8);
//  s_eepromdata_deal[ADDRE_F3_FLOW_L] = (uint8_t)g_F3.flow;
  
	s_eepromdata_deal[ADDRE_F1_TIMER_H] = (uint8_t)(g_F1.time_h >> 8);
  s_eepromdata_deal[ADDRE_F1_TIMER_L] = (uint8_t)g_F1.time_h;
	s_eepromdata_deal[ADDRE_F2_TIMER_H] = (uint8_t)(g_F2.time_h >> 8);
  s_eepromdata_deal[ADDRE_F2_TIMER_L] = (uint8_t)g_F2.time_h;
//	s_eepromdata_deal[ADDRE_F3_TIMER_H] = (uint8_t)(g_F3.time_h >> 8);
//  s_eepromdata_deal[ADDRE_F3_TIMER_L] = (uint8_t)g_F3.time_h;  
	s_eepromdata_deal[ADDRE_TDSIN_REF_H] = (uint8_t)(g_TDSIn_Ref_EE >> 8);
  s_eepromdata_deal[ADDRE_TDSIN_REF_L] = (uint8_t)g_TDSIn_Ref_EE;
  
	s_eepromdata_deal[ADDRE_TDSOUT_REF_H] = (uint8_t)(g_TDSOut_Ref_EE >> 8);
  s_eepromdata_deal[ADDRE_TDSOUT_REF_L] = (uint8_t)g_TDSOut_Ref_EE;
  s_eepromdata_deal[ADDRE_FORCLRTIME] = (uint8_t)(g_FClrWarnTimer / 60);
	if(g_FClrWarnTimer % 60)
	{//1分钟没有到+1分钟
		s_eepromdata_deal[ADDRE_FORCLRTIME] += 1;
	}	
  s_eepromdata_deal[ADDRE_FORCETIME] = (uint8_t)(g_Force_ClrTimer / 60);
	if(g_Force_ClrTimer % 60)
	{//1分钟没有到+1分钟
		s_eepromdata_deal[ADDRE_FORCETIME] += 1;
	}	
	s_eepromdata_deal[ADDRE_TDSLAST_H] = (uint8_t)(g_TDSOUT_Last >> 8);
  s_eepromdata_deal[ADDRE_TDSLAST_L] = (uint8_t)g_TDSOUT_Last;
	
//	s_eepromdata_deal[ADDRE_TDSIN_REF_H] = (uint8_t)(g_TDSIn_Ref_EE >> 8);
//  s_eepromdata_deal[ADDRE_TDSIN_REF_L] = (uint8_t)g_TDSIn_Ref_EE;
	
	for(s_eeprom_buf1 = 1;s_eeprom_buf1 < ADDRE_CHECKSUM;s_eeprom_buf1++)
	{
		if (s_eepromdata_deal[s_eeprom_buf1] != s_eepromdata_buf[s_eeprom_buf1])
		{//判断数据是否变化
			b_Data_Writer_En = 1;
			break;
		}
	}   	
}

//------------------------------------------------------------------------------//
/*
*@Function	: Data_move
*@Description	: 搬运数据
*@param in	: none
*@param		: none
*@return	: none
*/
//------------------------------------------------------------------------------//
void Data_move(void)
{
	for(s_eeprom_buf1 = 1;s_eeprom_buf1 < ADDRE_CHECKSUM;s_eeprom_buf1++)
	{
    s_eepromdata_buf[s_eeprom_buf1] = s_eepromdata_deal[s_eeprom_buf1];
	} 	
}

/*----------End of program code----------*/
