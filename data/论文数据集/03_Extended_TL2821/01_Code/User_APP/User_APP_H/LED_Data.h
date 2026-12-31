//*********************************************************************************************************************************************	
// File   :  .h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef _LED_Data_h_
#define _LED_Data_h_
//*********************************************************************************************************************************************	
#define					R_LED						0x0F					//LEDBUFF[0] 
#define					G_LED						0x0F					//LEDBUFF[1] 
#define					B_LED						0x0F					//LEDBUFF[2] 

//*********************************************************************************************************************************************	
#define					SP1_LED					0x10					//LEDBUFF[0]
#define					SP2_LED					0x10					//LEDBUFF[1]
#define					SP3_LED					0x10					//LEDBUFF[2]
#define					SP4_LED					0x10					//LEDBUFF[3]

//*********************************************************************************************************************************************	
#define					Power_LED				0x01					//LEDBUFF[3]
#define					Sleep_LED				0x02					//LEDBUFF[3]
#define					Life_LED				0x02					//LEDBUFF[3] 
#define					Auto_LED				0x04					//LEDBUFF[3]


//*********************************************************************************************************************************************	
extern xdata unsigned char FlashTime;					//…¡À∏¥Œ ˝
//extern xdata unsigned char RemainLife;
extern xdata unsigned char GASMode;
extern xdata unsigned char FANMode;
extern xdata unsigned char MS500Count;
extern xdata unsigned int  S_4000ms;
extern xdata unsigned char PMLevel;

extern bit F_ChipSunTest;

extern bit F_AP_1H;
extern bit F_500MS;

//*********************************************************************************************************************************************	
void LED_Data_MAINLOOP();
void SetDispdata(void);
void Disp16to10(unsigned int temp);

#endif


