//*********************************************************************************************************************************************	
// FileName  : .c
// Project   : 
// Author    : Chen Jia Sheng
//*********************************************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
#include "User_APP/User_APP_H/00_User_APP.h"
//*********************************************************************************************************************************************	
#include <intrins.h>                            					 // for _nop_
#include <absacc.h>																				 // for CBYTE
//*********************************************************************************************************************************************	
/*ISP操作注意事项：
1.5703 ISP 即支持页写模式,也支持字节写模式,写一次Flash不管你设置的数据长度为多大,系统一次都是写1Page(32或64Byte).
2.5703内置8KB的程序存储(IROM),均分为256页(每页32Byte),程序中的第1页与最后一页不可以进行ISP操作,否则会导致上电错误或复位错误.
3.当你需要写10Byte数据到Flash中,那么那么就需要定义10Byte的Ram,且Ram只能定义在idata,不能定义在xdata.

4.5829 ISP 即支持页写模式,也支持字节写模式,写一次Flash不管你设置的数据长度为多大,系统一次都是写1Page(64Byte).
5.5829内置32KB的程序存储(IROM),均分为512页(每页64Byte),程序中的前10页与最后一页不可以进行ISP操作,否则会导致上电错误或复位错误.

*/
idata uint16_t r_read_rom_addr ;
idata uint8_t r_isp_write_data[ADDRE_LEN] = {0};						//需写Flash的数据
idata uint8_t r_isp_read_data2[ADDRE_LEN] = {0};						//读出Flash中的数据
idata uint8_t PAGECount;																		//当前页码数
//*************************************************************************************************************************** 
bit F_EEPROM_ERR;
bit F_Read_OK;
bit F_EEPROMLife;

//*************************************************************************************************************************** 
//ISP数据准备
//*************************************************************************************************************************** 
void ISPinit(void)
{
	uint8_t i=0,CheckSum;	
//*************************************************************************************************************************** 	
//要存储的数据在此准备	
	r_isp_write_data[ADDRE_Minutes]    = EEPROM_Minutes;
	r_isp_write_data[ADDRE_Hours]      = EEPROM_Hours;
	r_isp_write_data[ADDRE_Days]       = EEPROM_Days;
//	r_isp_write_data[ADDRE_POWER]      = F_POWERON;		
//	r_isp_write_data[ADDRE_WorkMode]   = WorkMode;		
//	r_isp_write_data[ADDRE_FANMode]    = FANMode;	
//	r_isp_write_data[ADDRE_Time_SET]   = TimeHours_SET;	
	r_isp_write_data[ADDRE_Minutes_UV] = EEPROM_Minutes_UV;
	r_isp_write_data[ADDRE_Hours_UV]   = EEPROM_Hours_UV;
	r_isp_write_data[ADDRE_Days_UV]    = EEPROM_Days_UV;	
////	r_isp_write_data[ADDRE_PARU1] 		 = PARU1;
////	r_isp_write_data[ADDRE_PARU2] 		 = PARU2;
////	r_isp_write_data[ADDRE_PARU3] 		 = PARU3;
////	r_isp_write_data[ADDRE_HARU1] 		 = HARU1;		//湿度的中级指数门槛值
////	r_isp_write_data[ADDRE_HARU2] 		 = HARU2;		//湿度的高级指数门槛值
////	r_isp_write_data[ADDRE_TARU1] 		 = TARU1;		//温度的中级指数门槛值
////	r_isp_write_data[ADDRE_TARU2] 		 = TARU2 ;		//温度的高级指数门槛值	
////	r_isp_write_data[ADDRE_GARU1] 		 = GARU1;	
////	r_isp_write_data[ADDRE_GARU2] 		 = GARU2;	
	r_isp_write_data[ADDRE_Days2]      = EEPROM_Days;	
	
	CheckSum = 0;
	
	for(i=0;i<ADDRE_CHECK1;i++)
	{
		CheckSum += r_isp_write_data[i];
	}
	r_isp_write_data[ADDRE_CHECK1] = CheckSum;
	r_isp_write_data[ADDRE_CHECK2] = ~CheckSum;	
	r_isp_write_data[ADDRE_DATAEND] = c_enddata;		
	
}

//*************************************************************************************************************************** 
//读ISP 读指rom地址的值
//***************************************************************************************************************************
void ReadLifeData(uint16_t EEROM_Addr_Data)
{
	uint8_t i=0,CheckSum;	
//*************************************************************************************************************************** 	
//读取数据 
	ISPpageread1(EEROM_Addr_Data);
	NOP(10);
	
	CheckSum = 0;
	for(i=0;i<ADDRE_CHECK1;i++)
	{
		CheckSum += r_isp_read_data2[i];
	}	
	if((r_isp_read_data2[ADDRE_CHECK1] == CheckSum)&&(r_isp_read_data2[ADDRE_CHECK1] == ~r_isp_read_data2[ADDRE_CHECK2])&&(r_isp_read_data2[ADDRE_DATAEND] == c_enddata))	
	{//验证通过 校验和正确，反码和尾码也正确	
//***************************************************************************************************************************
//寿命数据 		
			EEPROM_Minutes = r_isp_read_data2[ADDRE_Minutes];
			EEPROM_Hours   = r_isp_read_data2[ADDRE_Hours];
//			F_POWERON      = r_isp_read_data2[ADDRE_POWER]; 
//			if(F_POWERON)
//			{
//				WorkMode = r_isp_read_data2[ADDRE_WorkMode];
//				if(WorkMode)
//				{
//					FANMode = 2;
//				}
//				else
//				{
//					FANMode = r_isp_read_data2[ADDRE_FANMode];	
//				}
//			}
//			else
//			{
//				WorkMode = 0;
//				FANMode = 2;
//			}				

//			TimeHours_SET = r_isp_read_data2[ADDRE_Time_SET];
//			
//			F_POWERON = 0;
//		

		//寿命天数取小的那一个	
			if(r_isp_read_data2[ADDRE_Days] <= r_isp_read_data2[ADDRE_Days2])
			{
				EEPROM_Days = r_isp_read_data2[ADDRE_Days];
			}
			else
			{
				EEPROM_Days = r_isp_read_data2[ADDRE_Days2];
				
			}

			
	}
	else
	{
		F_EEPROM_ERR = 1;
		
	}
		
}
//*************************************************************************************************************************** 
//上电读ISP 并判断下一次的写地址 
//*************************************************************************************************************************** 
void Read_ISP_Data(uint16_t EEROMFirstAddr)
{
//L_ISP_ADDR2=L_ISP_ADDR11 共20页。 每页的数据顺序：
//0：寿命的分    1：寿命小时     2：寿命天数    3:开关机状态  4:睡眠、自动、手动        
//5: FANMode(手动风速)    6:定时设置的小时	 	
	uint16_t EEROM_Addr_Now;	
	
	F_Read_OK = 0;
	while(!F_Read_OK)
	{
		wdtc();
//当前MCU 5703每次读写都是32个字节		
		EEROM_Addr_Now = EEROMFirstAddr+EEPROM_Byte*PAGECount; 
//读取当前地址数据		
		ISPpageread1(EEROM_Addr_Now);											
		if((r_isp_read_data2[ADDRE_CHECK1]==0xFF)&&(r_isp_read_data2[ADDRE_CHECK2]==0xFF)&&(r_isp_read_data2[ADDRE_DATAEND]==0xFF))
		{//说明此页还没写   注意有的单片机是0x00,松瀚的是0xFF    //这里需要排除首次上电
			if(PAGECount)
			{//下次的写入从PAGECount-1页写
				EEROMFirstAddr = EEROM_Addr_Now- EEPROM_Byte;
			}
			else
			{ //如果是第0页，则把末页地址给出
				EEROMFirstAddr = L_ISP_ADDR_Last_1;			
			}

			ReadLifeData(EEROMFirstAddr);		
//*************************************************************************************************************************** 
			if(F_EEPROM_ERR)
			{//当前页数据出错	
				F_EEPROM_ERR = 0;				
				if(PAGECount>1)
				{//读取PAGECount-2的数据	
					EEROMFirstAddr = EEROM_Addr_Now- EEPROM_Byte*2;
				}
				else if(PAGECount ==1)
				{ //如果是第1页，则把末页地址给出
					EEROMFirstAddr = L_ISP_ADDR_Last_1;				
				}					
				else 
				{ //如果是第0页，则把倒数第2页地址给出
					EEROMFirstAddr = L_ISP_ADDR_Last_2;				
				}
				
				ReadLifeData(EEROMFirstAddr);				
			}
//如果有读取数据，则退出			
			F_Read_OK = 1;

		}
		else
		{
			PAGECount++;
//***************************************************************************************************************************
//防意外处理	页数异常		
			if(PAGECount>PAGE_Num_Max-1)
			{//异常
				PAGECount = PAGE_Num_Max-1;
				F_Read_OK = 1;
				F_EEPROM_ERR = 1;

			}			
		}

	}

	if(F_EEPROM_ERR)
	{//连续2页的数据或页数异常错误，则都视为首次上电，则需要初始化
		F_EEPROM_ERR = 0;
//***************************************************************************************************************************
//首次上电 在此进行数据初始化	
		
//		EEPROM_Minutes = 0;
//		EEPROM_Hours = 0;
//		EEPROM_Days = 0;

//		F_POWERON = 0; 
//		
//		WorkMode = 0;		
//		FANMode = 2;	
//		TimeHours_SET = 0;	
		
//***************************************************************************************************************************		
		F_EEPROMLife = 1;
		PAGECount = 0;		
//先数据		
		EEPROM_Life();

	}	
}


//***************************************************************************************************************************
//
//*************************************************************************************************************************** 
void EEPROM_Life()
{	
	unsigned int  temp,temp1;
	unsigned char i,CheckSum;
	while(F_EEPROMLife)
	{	
//*************************************************************************************************************************** 
//地址处理	
		if(PAGECount<PAGE_Num_Max-1)
		{//不是最后一页
			temp = L_ISP_ADDR0+EEPROM_Byte*PAGECount;
			temp1 = temp+EEPROM_Byte;
		}
		else if(PAGECount==PAGE_Num_Max-1)
		{//最后一页
			temp  = L_ISP_ADDR_Last_1;
			temp1 = L_ISP_ADDR0;		
			
		}
		else
		{//数据页异常 从第0页开始写
			PAGECount = 0;
			temp = L_ISP_ADDR0;
			temp1 = L_ISP_ADDR1;		
		}
//*************************************************************************************************************************** 
//当前页写入数据并读取验证
		ISPinit();	
		ISPpagewrite(temp,&r_isp_write_data);					//页写入	
		NOP(10);
		ISPpageread1(temp);														//读出	
//*************************************************************************************************************************** 
//下一页写入0xFF	
		for(i=0;i<ADDRE_LEN;i++)
		{
				r_isp_write_data[i] = 0xFF;
		}
		ISPpagewrite(temp1,&r_isp_write_data);				//擦除	因为映达没有擦除指令用写入0xFF替代，这样寿命会减半
		NOP(10);
//*************************************************************************************************************************** 
//验证写入的数据是否正常
		CheckSum = 0;
		for(i=0;i<ADDRE_CHECK1;i++)
		{
			CheckSum += r_isp_read_data2[i];
		}				

		if((r_isp_read_data2[ADDRE_CHECK1] == CheckSum)&&(r_isp_read_data2[ADDRE_CHECK1] == ~r_isp_read_data2[ADDRE_CHECK2])&&(r_isp_read_data2[ADDRE_DATAEND] == c_enddata))	
		{//验证通过 校验和正确，反码和尾码也正确	 
			F_EEPROMLife = 0;
			PAGECount++;
			if(PAGECount>PAGE_Num_Max-1)
			{//下次写入的页码
				PAGECount = 0;
			}		
		}
	}

}


//*********************************************************************************************************************************************	
//写ISP
//*********************************************************************************************************************************************	
void ISPpagewrite(uint16_t EEROMFirstAddr,uint8_t *r_ram_address)
{
	WDTR = 0x5a;															//清狗
  PERAM = (uint8_t)r_ram_address;						//数据缓存器(IRAM)的第一个地址
	
	PEROMH = EEROMFirstAddr >> 8;							//页编程(IROM)的第一个地址(15bit-8bit)
	
	PEROML = (EEROMFirstAddr & 0x00f0);				//页编程(IROM)的第一个地址(7bit-5bit)
	PECMD = 0x5a;															//开始ISP操作	
	_nop_();
	_nop_();	
}	

//*********************************************************************************************************************************************	
//读ISP 读指rom地址的值
//*********************************************************************************************************************************************	
void ISPpageread1(uint16_t EEROMFirstAddr)
{
	uint8_t i= 0;	
	
	r_read_rom_addr  = EEROMFirstAddr;
	
	for(i=0;i<ADDRE_LEN;i++)
	{
		r_isp_read_data2[i] = CBYTE[r_read_rom_addr];
		r_read_rom_addr++;
	}
}





