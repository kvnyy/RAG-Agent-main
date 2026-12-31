//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _EEPROM_H_
#define _EEPROM_H_
//********************************************************************************************************************************************* 
#define CustomTestOK					0x99
#define F_Life_ACC						0						//寿命加速：1加速   0正常  

//********************************************************************************************************************************************* 
#if F_Life_ACC	
	#define Life_Hours						10				//加速测试10分钟寿命到  1秒1分钟
#else 
	#define Life_Hours						4320			//寿命小时
//	#define Life_Hours						1000			//调试程序的寿命小时

#endif

#define Life_Bai1_Minute			2592				//寿命分钟   Life_Hours*60/100 = Life_Hours/10*6 =432*6 =2592

//*********************************************************************************************************************************************

//*********************************************************************************************************************************************
extern idata uint8_t PAGECount;

extern xdata unsigned char EEPROM_Days;
extern xdata unsigned char EEPROM_Hours;
extern xdata unsigned char EEPROM_Minutes;
extern xdata unsigned char EEPROM_Minutes_UV;		
extern xdata unsigned char EEPROM_Hours_UV;
extern xdata unsigned char EEPROM_Days_UV;
extern xdata unsigned char RemainLife;

//*********************************************************************************************************************************************
extern bit F_EEPROMLife;							//EEPROM存储旗标
extern bit F_Cal_Life;
extern bit F_TianRui_Test;						//天瑞厂测旗标
extern bit F_1Hour;
extern bit F_LifeNear;
extern bit F_LifeOver;
extern bit F_EEPROM_ERR;
extern bit F_EE_RFID;	

//*********************************************************************************************************************************************
void ISPinit(void);
void PowerONISPpageread(uint16_t EEROMFirstAddr);
//*********************************************************************************************************************************************
void EEPROM_Life();
void PowerON_ReadISP();
void LifeHoursCal();


#endif