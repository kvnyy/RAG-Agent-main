//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _DUST_PWM_h_
#define _DUST_PWM_h_
//*********************************************************************************************************************************************	
#define Dust_PM1003					1			//1 PM1003    2  PM2005
#define Dust_PM2005					2			//1 PM1003    2  PM2005
#define Dust_Select					Dust_PM1003	


#define	CriticalValve				5					//等级切换缓冲带

#define PARU1								35
#define PARU2								75
//#define PARU3								135

//*********************************************************************************************************************************************	
extern xdata unsigned char Dust_RX10MS;
extern xdata unsigned int  PM1D0Valve;		//PM1.0数据
extern xdata unsigned int  PM2D5Valve;		//PM2.5数据
//extern xdata unsigned int  PM2D5Valve2;		//PM2.5数据2  异常辅助判断寄存器
extern xdata unsigned int  PM2D5Valve3;
extern xdata unsigned char DustVCC_Count;
extern xdata unsigned char DustVCC_Count1;
extern xdata unsigned int  PM2D5Valve_NEW;
//extern xdata unsigned int  PARU1;				//PM2.5的1级指数门槛值
//extern xdata unsigned int  PARU2;				//PM2.5的2级指数门槛值
//extern xdata unsigned int  PARU3;				//PM2.5的3级指数门槛值
extern xdata unsigned char PMLevel;

//*********************************************************************************************************************************************	
extern bit F_Display_PM;								//PM数据有效后才开始显示
extern bit F_PM_OK;											//异常辅助判断旗标	
extern bit F_DustERR;										//粉尘传感器异常旗标
extern bit F_PWM_LOW;
extern bit F_Dust_WaiBu;
extern bit F_POWERON;																//开关机旗标
extern bit F_PM25_OK;
extern bit F_RGB_ON_20S;

//*********************************************************************************************************************************************	
void Dust_PWM_Mode();
void Get_Dust_PWM();
void Dust_PWM_Mainloop();
void Level_Manage();

#endif


