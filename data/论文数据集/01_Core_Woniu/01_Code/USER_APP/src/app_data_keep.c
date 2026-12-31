/**************************************************************************
Copyright	: 
File name	: app_data_keep.c
Author	 	: 
Version	 	: V0.2
Created Date	：2023/11/16
Function 	: 数据保存
Description	: 存储数据处理.内部eepromm.存储需掉电记忆数据
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:

**------------------------------------------------------------------------*/

/*include---------------------------------------------------*/
#include "app_data_keep.h"
#include "app_filter_deal.h"
#include "app_tds_cal.h"
#include "api_canane_wifi_protocol.h"
//#include ".\USER_APP\inc\app_work_statues.h"
//#include ".\USER_APP\inc\app_key_deal.h"
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*Global Variable-------------------------------------------*/
uint8_t g_FlagData_EE = 0;      //存储标志位
uint16_t g_TDSOut_Ref_EE = 0;   //出水TDS校准参数，存储
uint16_t g_TDSIn_Ref_EE = 0;    //进水TDS校准参数，存储
/*Private Variable------------------------------------------*/
//static xdata TimeDly_t s_eeprom_TimeDly;			//数据保存.计数器
static uint8_t s_eepromdata_buf[ADDRE_LEN] = {0};   //数据保存.eeprom data array
static uint8_t s_eepromdata_deal[ADDRE_LEN] = {0};  //处理数据得到的值, 保存的时候会从deal拷贝到buf中
static uint16_t s_eeprom_buf1;  //计算的中间变量
static CS_FourByte_Type s_eeprom_calbuf = {0x00000000};
static CS_TwoByte_Type s_eeprom_u16buf = {0x0000};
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
	/* 100ms时基 */
	Data_deal();	//数据处理	
	if (b_Data_Writer_En == 1) {	/*写数据*/		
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
	if (Eeprom_Frame_Read(s_eepromdata_buf) == 0)		//无效
	{
		/*读取块失败*/ //-->赋初值		
		g_F1.time_h = 0;
		g_F2.time_h = 0;
		g_F1.flow = 0;
		g_F2.flow = 0;
		g_F2_AllFlow_L = 0;
		g_Watervoltotal_L = 0;
		g_watervoldaily_L = 0;
		g_purifiedtimetotal_T = 0;
		g_F2_Daily_L = 0;
		g_uptime_T = 0;
		g_usagecounttotal = 0;
		g_usagecountdaily = 0;
		g_wifi_autodisled = WF_AUTOLED_OPEN;
		g_TDSOut_Ref_EE = 2100;
		g_TDSIn_Ref_EE = 2100;
		
		b_Data_Writer_En = 1;		//writer eeprom
		b_Eep_Erase_En = 1;		//erase eeprom
		Eep_Frame_num = 0;		//frame.num.clr    		
	}
	else		//有效
	{
		/*读取数据成功，数据传递*/
		if (s_eepromdata_buf[ADDRE_FLAG] & C_AUTODISLEDSW_F)
		{/*自动息屏*/
			g_wifi_autodisled = WF_AUTOLED_OPEN;
		}
		else
		{/*自动息屏灭*/
			g_wifi_autodisled = WF_AUTOLED_CLOSE;
		}
		
		g_F1.time_h = (uint16_t)s_eepromdata_buf[ADDRE_F1_TIMER_H];
		g_F1.time_h <<= 8;
		g_F1.time_h += s_eepromdata_buf[ADDRE_F1_TIMER_L];
		
		g_F2.time_h = (uint16_t)s_eepromdata_buf[ADDRE_F2_TIMER_H];
		g_F2.time_h <<= 8;
		g_F2.time_h += s_eepromdata_buf[ADDRE_F2_TIMER_L];

		g_F1.flow = (uint16_t)s_eepromdata_buf[ADDRE_F1_FLOW_H];
		g_F1.flow <<= 8;
		g_F1.flow += s_eepromdata_buf[ADDRE_F1_FLOW_L];		

		g_F2.flow = (uint16_t)s_eepromdata_buf[ADDRE_F2_FLOW_H];
		g_F2.flow <<= 8;
		g_F2.flow += s_eepromdata_buf[ADDRE_F2_FLOW_L];	

		s_eeprom_calbuf.uniByte[0] = s_eepromdata_buf[ADDRE_ALLFLOW_4H];
		s_eeprom_calbuf.uniByte[1] = s_eepromdata_buf[ADDRE_ALLFLOW_3H];
		s_eeprom_calbuf.uniByte[2] = s_eepromdata_buf[ADDRE_ALLFLOW_2H];
		s_eeprom_calbuf.uniByte[3] = s_eepromdata_buf[ADDRE_ALLFLOW_1H];
		g_F2_AllFlow_L = s_eeprom_calbuf.uniDWord;

    	s_eeprom_u16buf.uniByte[0] = s_eepromdata_buf[ADDRE_WATERVOLDAILY_H];
		s_eeprom_u16buf.uniByte[1] = s_eepromdata_buf[ADDRE_WATERVOLDAILY_L];
		g_watervoldaily_L = s_eeprom_u16buf.uniWord;
			
		s_eeprom_calbuf.uniByte[0] = s_eepromdata_buf[ADDRE_WATERVOLTATAL_4H];
		s_eeprom_calbuf.uniByte[1] = s_eepromdata_buf[ADDRE_WATERVOLTATAL_3H];
		s_eeprom_calbuf.uniByte[2] = s_eepromdata_buf[ADDRE_WATERVOLTATAL_2H];
		s_eeprom_calbuf.uniByte[3] = s_eepromdata_buf[ADDRE_WATERVOLTATAL_1H];
		g_Watervoltotal_L = s_eeprom_calbuf.uniDWord;	

    	s_eeprom_u16buf.uniByte[0] = s_eepromdata_buf[ADDRE_PURIFIEDTIMETOTAL_H];
		s_eeprom_u16buf.uniByte[1] = s_eepromdata_buf[ADDRE_PURIFIEDTIMETOTAL_L];
		g_purifiedtimetotal_T = s_eeprom_u16buf.uniWord;

    	s_eeprom_u16buf.uniByte[0] = s_eepromdata_buf[ADDRE_UPTIME_H];
		s_eeprom_u16buf.uniByte[1] = s_eepromdata_buf[ADDRE_UPTIME_L];
		g_uptime_T = s_eeprom_u16buf.uniWord;

    	s_eeprom_u16buf.uniByte[0] = s_eepromdata_buf[ADDRE_USAGECOUNTTOTAL_H];
		s_eeprom_u16buf.uniByte[1] = s_eepromdata_buf[ADDRE_USAGECOUNTTOTAL_L];
		g_usagecounttotal = s_eeprom_u16buf.uniWord; 

		g_usagecountdaily = s_eepromdata_buf[ADDRE_USAGECOUNT];
			
		g_TDSOut_Ref_EE = (uint16_t)s_eepromdata_buf[ADDRE_TDSOUT_REF_H];
		g_TDSOut_Ref_EE <<= 8;
		g_TDSOut_Ref_EE += s_eepromdata_buf[ADDRE_TDSOUT_REF_L];
		Write_TDS_CheckValue(1,g_TDSOut_Ref_EE);
    
		g_TDSIn_Ref_EE = (uint16_t)s_eepromdata_buf[ADDRE_TDSIN_REF_H];
		g_TDSIn_Ref_EE <<= 8;
		g_TDSIn_Ref_EE += s_eepromdata_buf[ADDRE_TDSIN_REF_L];
		Write_TDS_CheckValue(0,g_TDSIn_Ref_EE);	

		s_eeprom_u16buf.uniByte[0] = s_eepromdata_buf[ADDRE_DRINGKDAILY_H];
		s_eeprom_u16buf.uniByte[1] = s_eepromdata_buf[ADDRE_DRINGKDAILY_L];
		g_F2_Daily_L = s_eeprom_u16buf.uniWord;    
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
  	s_eepromdata_deal[ADDRE_FLAG] = 0x00;
	/*屏蔽泵超时*/
	if (g_wifi_autodisled)
	{
		s_eepromdata_deal[ADDRE_FLAG] |= C_AUTODISLEDSW_F;
	}
	
	s_eepromdata_deal[ADDRE_F1_TIMER_H] = (uint8_t)(g_F1.time_h >> 8);
  	s_eepromdata_deal[ADDRE_F1_TIMER_L] = (uint8_t)g_F1.time_h;
	
	s_eepromdata_deal[ADDRE_F2_TIMER_H] = (uint8_t)(g_F2.time_h >> 8);
  	s_eepromdata_deal[ADDRE_F2_TIMER_L] = (uint8_t)g_F2.time_h;

	s_eepromdata_deal[ADDRE_F1_FLOW_H] = (uint8_t)(g_F1.flow >> 8);
  	s_eepromdata_deal[ADDRE_F1_FLOW_L] = (uint8_t)g_F1.flow;

	s_eepromdata_deal[ADDRE_F2_FLOW_H] = (uint8_t)(g_F2.flow >> 8);
  	s_eepromdata_deal[ADDRE_F2_FLOW_L] = (uint8_t)g_F2.flow; 	
	
	s_eeprom_calbuf.uniDWord = g_F2_AllFlow_L;
	s_eepromdata_deal[ADDRE_ALLFLOW_4H] = s_eeprom_calbuf.uniByte[0];
	s_eepromdata_deal[ADDRE_ALLFLOW_3H] = s_eeprom_calbuf.uniByte[1];
	s_eepromdata_deal[ADDRE_ALLFLOW_2H] = s_eeprom_calbuf.uniByte[2];
	s_eepromdata_deal[ADDRE_ALLFLOW_1H] = s_eeprom_calbuf.uniByte[3];	

  	s_eeprom_u16buf.uniWord = g_watervoldaily_L;
	s_eepromdata_deal[ADDRE_WATERVOLDAILY_H] = s_eeprom_u16buf.uniByte[0];
	s_eepromdata_deal[ADDRE_WATERVOLDAILY_L] = s_eeprom_u16buf.uniByte[1];
	
	s_eeprom_calbuf.uniDWord = g_Watervoltotal_L;	
	s_eepromdata_deal[ADDRE_WATERVOLTATAL_4H] = s_eeprom_calbuf.uniByte[0];
	s_eepromdata_deal[ADDRE_WATERVOLTATAL_3H] = s_eeprom_calbuf.uniByte[1];
	s_eepromdata_deal[ADDRE_WATERVOLTATAL_2H] = s_eeprom_calbuf.uniByte[2];
	s_eepromdata_deal[ADDRE_WATERVOLTATAL_1H] = s_eeprom_calbuf.uniByte[3];

	s_eeprom_u16buf.uniWord = g_purifiedtimetotal_T;
	s_eepromdata_deal[ADDRE_PURIFIEDTIMETOTAL_H] = s_eeprom_u16buf.uniByte[0];
	s_eepromdata_deal[ADDRE_PURIFIEDTIMETOTAL_L] = s_eeprom_u16buf.uniByte[1];    

	s_eeprom_u16buf.uniWord = g_uptime_T;
	s_eepromdata_deal[ADDRE_UPTIME_H] = s_eeprom_u16buf.uniByte[0];
	s_eepromdata_deal[ADDRE_UPTIME_L] = s_eeprom_u16buf.uniByte[1];

	s_eeprom_u16buf.uniWord = g_usagecounttotal;
  	s_eepromdata_deal[ADDRE_USAGECOUNTTOTAL_H] = s_eeprom_u16buf.uniByte[0];
	s_eepromdata_deal[ADDRE_USAGECOUNTTOTAL_L] = s_eeprom_u16buf.uniByte[1]; 	

  	s_eepromdata_deal[ADDRE_USAGECOUNT] = g_usagecountdaily;

	s_eepromdata_deal[ADDRE_TDSOUT_REF_H] = (uint8_t)(g_TDSOut_Ref_EE >> 8);
  	s_eepromdata_deal[ADDRE_TDSOUT_REF_L] = (uint8_t)g_TDSOut_Ref_EE;
	
	s_eepromdata_deal[ADDRE_TDSIN_REF_H] = (uint8_t)(g_TDSIn_Ref_EE >> 8);
  	s_eepromdata_deal[ADDRE_TDSIN_REF_L] = (uint8_t)g_TDSIn_Ref_EE;	

	s_eeprom_u16buf.uniWord = g_F2_Daily_L;
  	s_eepromdata_deal[ADDRE_DRINGKDAILY_H] = s_eeprom_u16buf.uniByte[0];
	s_eepromdata_deal[ADDRE_DRINGKDAILY_L] = s_eeprom_u16buf.uniByte[1];  

	//数据变化检测 对比 s_eepromdata_deal 与 s_eepromdata_buf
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
	uint8_t Check_sum_temp = 0;
	for(s_eeprom_buf1 = 1;s_eeprom_buf1 < ADDRE_CHECKSUM;s_eeprom_buf1++)
	{
    	s_eepromdata_buf[s_eeprom_buf1] = s_eepromdata_deal[s_eeprom_buf1];
		Check_sum_temp += s_eepromdata_buf[s_eeprom_buf1];
	}
	/*校验和*/
	s_eepromdata_buf[s_eeprom_buf1] = Check_sum_temp;
	/*头码和尾码*/
	s_eepromdata_buf[0] = EE_STAR1_CODE;
	s_eepromdata_buf[ADDRE_START2] = EE_STAR2_CODE;
}

/*----------End of program code----------*/
