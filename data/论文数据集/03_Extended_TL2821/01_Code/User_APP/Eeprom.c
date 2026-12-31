//*********************************************************************************************************************************************	
//  * @file    eeprom.c
//  * @attention
//  * (c)Copyright  chipsum CO.,Ltd 2020
//  * ALL RIGHTS RESERVED
//  * Discribe: 
//  *
//  * Author  : 
//  * Compiler: Keil 5
//  * Update List:
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
	
//*********************************************************************************************************************************************	
#define c_enddata    	0xAA 
#define c_page       	0       				//存储的页	


//*********************************************************************************************************************************************	
//存储地址
//*********************************************************************************************************************************************	
enum
{
	ADDRE_WorkMode = 0x00,      //
	ADDRE_EEPROM_Days,         	//	
	ADDRE_EEPROM_Hours,         //	
	ADDRE_EEPROM_Minutes,       //	
	
	ADDRE_F_POWERON_Old,				//		
	ADDRE_F_Auto,       				//	
	ADDRE_FANMode,       				//	
	ADDRE_F_Sleep_5S,  					//

	ADDRE_CHECK1,								//校验和
	ADDRE_CHECK2,								//校验和反码
	ADDRE_DATAEND,							//尾码
	ADDRE_LEN										//数据存储长度
	
};	

//*********************************************************************************************************************************************	
xdata uint16_t g_writer_blocknum = 0;//写入EEP的块数目

//*********************************************************************************************************************************************	
static xdata uint8_t  s_eepromdata_buf[ADDRE_LEN] = {0};
static xdata uint16_t s_eepwriter_blocknum = 0;               //写入页中的第几块地址
static xdata uint8_t  s_Eprom_Addr = 0;                       //写入的地址

//*********************************************************************************************************************************************	
xdata uint8_t EEPROM_Days;
xdata uint8_t EEPROM_Hours;
xdata uint8_t EEPROM_Minutes;	
xdata uint16_t EEPROM_Second;
xdata uint8_t RemainLife;
//*********************************************************************************************************************************************	
bit F_Writer_OK = 0;                                         //写使能 	
bit F_LifeOver;
bit F_POWERON_Old;
//*********************************************************************************************************************************************	
bit F_EEPROMLife;




//*********************************************************************************************************************************************	
//寿命计时累计计算
//*********************************************************************************************************************************************	
void Life_Cal()
{
	
	Second60S_PowerON++;
	if(Second60S_PowerON>250)
	{
		Second60S_PowerON = 250;
	}
	
//*********************************************************************************************************************************************	
//马达正在工作
	if(F_MotorON)
	{ //注意，平时不清0，因需要累计；上电记得清0
		EEPROM_Second++;		
		
		#if (F_Life_ACC ==1)
		if(EEPROM_Second>=2)	
		{//寿命加速不存储
			EEPROM_Second = 0;
			
			EEPROM_Minutes++;
			
//*********************************************************************************************************************************************
//寿命时间计算		
			if(EEPROM_Minutes>=2)
			{
				EEPROM_Minutes =0;
				EEPROM_Hours++;
				
				if(EEPROM_Hours>=2)
				{
					EEPROM_Hours=0;
					EEPROM_Days++;
				}	
			}			
		}
		#else
		if(EEPROM_Second>=600)	
		{ //10分钟存储一次
			EEPROM_Second = 0;			
			EEPROM_Minutes+=10;			
			F_EEPROMLife = 1;
//*********************************************************************************************************************************************
//寿命时间计算		
			if(EEPROM_Minutes>=60)
			{
				EEPROM_Minutes =0;
				EEPROM_Hours++;
				
				if(EEPROM_Hours>=24)
				{
					EEPROM_Hours=0;
					EEPROM_Days++;
					
				}	
			}
			
		}

	#endif
//*********************************************************************************************************************************************
//寿命限制		
		if(EEPROM_Days>250)
		{
			EEPROM_Days = 250;
		}		
		
	}	

}
//*********************************************************************************************************************************************	
//已经使用的寿命小时
//*********************************************************************************************************************************************	
void LifeHoursCal()
{
	unsigned int temp;
	unsigned long   temp1,temp2,temp3;	
//*********************************************************************************************************************************************	
	Life_Cal();
	
//*********************************************************************************************************************************************		
	temp = (unsigned int)EEPROM_Days * 24+ EEPROM_Hours;	
	if(temp>=Life_Hours)
	{
		F_LifeOver = 1;			//寿命到
		
	}
	else
	{
		F_LifeOver = 0;
	}

//*********************************************************************************************************************************************	
//计算百分比 EEPROM_Minutes EEPROM_Hours  EEPROM_Days	总时间：4320小时 259200分钟
	temp3 = EEPROM_Days;
	temp1 = temp3*1440;
	
	temp3 = EEPROM_Hours;
	temp2 = temp3*60;	
	
	temp1 = EEPROM_Minutes +temp2 + temp1;
	temp2 = temp1/Life_Bai1_Minute;
	if(temp2>=100)
	{
		RemainLife = 0;

	}
	else
	{
		RemainLife = 100-temp2;

	}

}

//*********************************************************************************************************************************************	
//
//*********************************************************************************************************************************************	
void Life_Clear(void)
{
	EEPROM_Days    = 0;
	EEPROM_Hours   = 0;
	EEPROM_Minutes = 0;	
	
}

//*********************************************************************************************************************************************	
//* Function       : EepromSaveRead_fun
//* Description    : 上电读取EEPROM的数据
//* Arguments      : none
//* Return         : none
//*********************************************************************************************************************************************	
void Eeprom_Read_fun(void)
{
	xdata uint16_t i = 0;
	xdata uint16_t j = 0;
	xdata uint8_t k = 0;
	xdata uint8_t check_sum = 0;
	xdata uint8_t dataread_temp = 0; 
	xdata uint16_t tds_chk_temp = 0;
	uint16_t dataread_blocknum_temp = 0;		
	
	for (i = 0; i < (1024/ADDRE_LEN); i++)
	{
		s_eepromdata_buf[ADDRE_CHECK1] = Eeprom_Read_Byte(c_page,((i+1)*ADDRE_LEN - 3));
		s_eepromdata_buf[ADDRE_CHECK2] = Eeprom_Read_Byte(c_page,((i+1)*ADDRE_LEN - 2));
		s_eepromdata_buf[ADDRE_DATAEND] = Eeprom_Read_Byte(c_page,((i+1)*ADDRE_LEN - 1));		
	
		if((s_eepromdata_buf[ADDRE_CHECK1] != ~s_eepromdata_buf[ADDRE_CHECK2]) && (s_eepromdata_buf[ADDRE_DATAEND] != c_enddata))
		{
				dataread_temp = 1;						
				s_eepwriter_blocknum = i;                                 //第i块写入数据							
				g_writer_blocknum = i;
		}
////////////////////////////////////////////////////////////////////////
	  if (dataread_temp == 1)
	  {
			dataread_temp = 0;
			dataread_blocknum_temp = i;
			if (i > 0)
			{
				dataread_blocknum_temp = i-1;
			}

			for(j = 0;j < ADDRE_LEN;j++)
			{
				s_eepromdata_buf[j]= Eeprom_Read_Byte(c_page,j+dataread_blocknum_temp*ADDRE_LEN);
			}					
			
				
			for (k = 0;k < ADDRE_CHECK1;k++)
			{
				check_sum += s_eepromdata_buf[k];
			}	
			
			if((check_sum == s_eepromdata_buf[ADDRE_CHECK1]) && (s_eepromdata_buf[ADDRE_DATAEND] == c_enddata))
			{
				/*数据正确*/
				WorkMode       = s_eepromdata_buf[ADDRE_WorkMode];
				EEPROM_Days    = s_eepromdata_buf[ADDRE_EEPROM_Days];
				EEPROM_Hours   = s_eepromdata_buf[ADDRE_EEPROM_Hours];
				EEPROM_Minutes = s_eepromdata_buf[ADDRE_EEPROM_Minutes];			
				
				F_POWERON_Old  = s_eepromdata_buf[ADDRE_F_POWERON_Old];
				F_Auto   			 = s_eepromdata_buf[ADDRE_F_Auto];
				FANMode 			 = s_eepromdata_buf[ADDRE_FANMode];	
				F_Sleep_5S 		 = s_eepromdata_buf[ADDRE_F_Sleep_5S];	
				
			}
			else
			{
				/*数据错误初始化*/
				F_Auto =0x01;	
				WorkMode=1;		//自动模式	

				Life_Clear();

			}												
			break;
	  }					 
	}

}	
	
//*********************************************************************************************************************************************	
//* Function       : datadeal_fun
//* Description    : 数据处理
//* Arguments      : none
//* Return         : none
//*********************************************************************************************************************************************	
void  datadeal_fun(void)
{
	uint8_t i,check_sum;

//*********************************************************************************************************************************************		
	s_eepromdata_buf[ADDRE_WorkMode]       = WorkMode;
	s_eepromdata_buf[ADDRE_EEPROM_Days]    = EEPROM_Days;
	s_eepromdata_buf[ADDRE_EEPROM_Hours]   = EEPROM_Hours;
	s_eepromdata_buf[ADDRE_EEPROM_Minutes] = EEPROM_Minutes;		

	if((F_ChipSunTest)||(!F_Customer_Test))
	{
		s_eepromdata_buf[ADDRE_F_POWERON_Old]  = 0;
	}
	else
	{
		s_eepromdata_buf[ADDRE_F_POWERON_Old]  = F_POWERON;
	}
	s_eepromdata_buf[ADDRE_F_Auto]				 = F_Auto;
	s_eepromdata_buf[ADDRE_FANMode]				 = FANMode;	
	if((F_Sleep_5S)||(F_Sleep))
	{
		s_eepromdata_buf[ADDRE_F_Sleep_5S]		 =	1;	
	}
	else
	{
		s_eepromdata_buf[ADDRE_F_Sleep_5S]		 =	0;	
	}	
	
	
	
	check_sum = 0;
	for (i = 0;i < ADDRE_CHECK1;i++)
	{
		check_sum += s_eepromdata_buf[i];
	}	
	s_eepromdata_buf[ADDRE_CHECK1] = check_sum;		
	s_eepromdata_buf[ADDRE_CHECK2] = ~check_sum;	
	s_eepromdata_buf[ADDRE_DATAEND] = c_enddata;		

}
//*********************************************************************************************************************************************	
//* Function       : EepromSaveDataLoop_fun   10ms
//* Description    : 数据存储
//* Arguments      : none
//* Return         : none
//*********************************************************************************************************************************************	
void Eeprom_Save_fun(void)
{
	uint8_t i;
 
	/*写入数据*/
	if(F_EEPROMLife)
	{
		F_EEPROMLife = 0;
		
		datadeal_fun();
		
		if (s_eepwriter_blocknum == (1024/ADDRE_LEN - 1))
		{//写完一页了
			Eeprom_Erase_Page();
			s_eepwriter_blocknum = 0;
		}

		for (i =0;i < ADDRE_LEN;i++)
		{
			Eeprom_Write_Byte(c_page,i+s_eepwriter_blocknum * ADDRE_LEN,*(s_eepromdata_buf + i));						 
		}			 
		 
		s_eepwriter_blocknum++;        
		F_Writer_OK = 1;					//
		g_writer_blocknum = s_eepwriter_blocknum;
			
	}	
	
}	

	
	
 	