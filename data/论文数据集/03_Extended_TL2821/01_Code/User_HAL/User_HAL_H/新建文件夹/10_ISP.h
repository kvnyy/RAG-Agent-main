//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _ISP_h_
#define _ISP_h_
//*********************************************************************************************************************************************
#define		MCU_Select				0		          											//1为5703   0为5829

#if MCU_Select 
#define		PAGE_Num_Max			20               										//数据的总页数
#define		EEPROM_Byte				0x0020          										//每次32字节，根据实际的MCU 5703选择0x0020 

#else 

#define		PAGE_Num_Max			20               										//数据的总页数
#define		EEPROM_Byte				0x0040          										//每次64字节，根据实际的MCU  5829选择0x0040

#endif

//***************************************************************************************************************************
//数据存储顺序
//*************************************************************************************************************************** 
//0：寿命的分    1：寿命小时     2：寿命天数    3:开关机状态  4:睡眠、自动、手动        
//5: FANMode(手动风速)    6:定时设置的小时	    	
enum
{
	ADDRE_Minutes = 0x00,			//寿命分
	ADDRE_Hours,							//寿命小时
	ADDRE_Days,								//寿命天数
//	ADDRE_POWER,							//开关机状态
//	ADDRE_WorkMode,						//工作模式
//	ADDRE_FANMode,						//手动模式风挡	
//	ADDRE_Time_SET,						//定时设置的小时	
	ADDRE_Minutes_UV,						//UV寿命分
	ADDRE_Hours_UV,							//UV寿命小时
	ADDRE_Days_UV,							//UV寿命天数
	
//	ADDRE_PARU1,	
//	ADDRE_PARU2,
//	ADDRE_PARU3,
//	ADDRE_HARU1,
//	ADDRE_HARU2,
//	ADDRE_TARU1,
//	ADDRE_TARU2,
//	ADDRE_GARU1,	
//	ADDRE_GARU2,	
	ADDRE_Days2,							//寿命天数	多放一个位置，2者之间取小的	
	ADDRE_CHECK1,								//数据校验和
	ADDRE_CHECK2,								//校验和反码		
	ADDRE_DATAEND,							//尾码0x55地址		
	ADDRE_LEN										//数据存储长度
	
};	
//***************************************************************************************************************************
#if MCU_Select 

#define		L_ISP_TestADDR			0x1D40                     					//ISP addr page 
#define		L_ISP_ADDR0					0x1D60                     					//ISP addr page  
#define		L_ISP_ADDR1					0x1D80                     					//ISP addr page 
#define		L_ISP_ADDR2					0x1DA0                     					//ISP addr page 
#define		L_ISP_ADDR3					0x1DC0                     					//ISP addr page 
#define		L_ISP_ADDR4					0x1DE0                     					//ISP addr page 
#define		L_ISP_ADDR5					0x1E00                     					//ISP addr page 
#define		L_ISP_ADDR6					0x1E20                     					//ISP addr page
#define		L_ISP_ADDR7					0x1E40                     					//ISP addr page
#define		L_ISP_ADDR8					0x1E60                     					//ISP addr page
#define		L_ISP_ADDR9					0x1E80                     					//ISP addr page
#define		L_ISP_ADDR10				0x1EA0                     					//ISP addr page
#define		L_ISP_ADDR11				0x1EC0                     					//ISP addr page
#define		L_ISP_ADDR12				0x1EE0                     					//ISP addr page
#define		L_ISP_ADDR13				0x1F00                     					//ISP addr page 
#define		L_ISP_ADDR14				0x1F20                     					//ISP addr page 
#define		L_ISP_ADDR15				0x1F40                     					//ISP addr page 250
#define		L_ISP_ADDR16				0x1F60                     					//ISP addr page 251
#define		L_ISP_ADDR17				0x1F80                     					//ISP addr page 252
#define		L_ISP_ADDR18				0x1FA0                     					//ISP addr page 253
#define		L_ISP_ADDR19				0x1FC0                     					//ISP addr page 254	//禁止占用ROM的第255页
//255为最后一页，禁止占用
#define		L_ISP_ADDR_Last_1		L_ISP_ADDR19               					//数据地址的最后一页			
#define		L_ISP_ADDR_Last_2		L_ISP_ADDR18               					//数据地址的倒数第2页		

#else 

#define		L_ISP_TestADDR			0x7A80                     					//ISP addr page 499
#define		L_ISP_ADDR0					0x7AC0                     					//ISP addr page 501 
#define		L_ISP_ADDR1					0x7B00                     					//ISP addr page 502 
#define		L_ISP_ADDR2					0x7B40                     					//ISP addr page 503 
#define		L_ISP_ADDR3					0x7B80                     					//ISP addr page 504
#define		L_ISP_ADDR4					0x7BC0                     					//ISP addr page 505
#define		L_ISP_ADDR5					0x7C00                     					//ISP addr page 506
#define		L_ISP_ADDR6					0x7C40                     					//ISP addr page 507
#define		L_ISP_ADDR7					0x7C80                     					//ISP addr page 508
#define		L_ISP_ADDR8					0x7CC0                     					//ISP addr page 509
#define		L_ISP_ADDR9					0x7D00                     					//ISP addr page 510
#define		L_ISP_ADDR10				0x7D40                     					//ISP addr page 501 
#define		L_ISP_ADDR11				0x7D80                     					//ISP addr page 502 
#define		L_ISP_ADDR12				0x7DC0                     					//ISP addr page 503 
#define		L_ISP_ADDR13				0x7E00                     					//ISP addr page 504
#define		L_ISP_ADDR14				0x7E40                     					//ISP addr page 505
#define		L_ISP_ADDR15				0x7E80                     					//ISP addr page 506
#define		L_ISP_ADDR16				0x7EC0                     					//ISP addr page 507
#define		L_ISP_ADDR17				0x7F00                     					//ISP addr page 508
#define		L_ISP_ADDR18				0x7F40                     					//ISP addr page 509
#define		L_ISP_ADDR19				0x7F80                     					//ISP addr page 510
//511为最后一页，禁止占用
#define		L_ISP_ADDR_Last_1		L_ISP_ADDR19               					//数据地址的最后一页			
#define		L_ISP_ADDR_Last_2		L_ISP_ADDR18               					//数据地址的倒数第2页		

#endif

//***************************************************************************************************************************
#define c_enddata    				0xAA 																//尾码
//***************************************************************************************************************************
extern idata uint8_t r_isp_read_data2[ADDRE_LEN];
extern idata uint8_t r_isp_write_data[ADDRE_LEN];
extern idata uint8_t PAGECount;

//***************************************************************************************************************************
extern bit F_EEPROM_ERR;
extern bit F_Custom_Test;
extern bit F_EEPROMLife;

//***************************************************************************************************************************
void Read_ISP_Data(uint16_t EEROMFirstAddr);
void ISPinit(void);
void ISPpagewrite(uint16_t EEROMFirstAddr,uint8_t *r_ram_address);
void ISPpageread1(uint16_t EEROMFirstAddr);
void EEPROM_Life();

#endif