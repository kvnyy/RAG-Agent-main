/*************************************************
Copyright: chipsun 2020
File name: drv_led_gpio.c
Author: 
Version: V00
Description:ledµÆµÄIO¿Ú³õÊ¼»¯

Others:
Log:20200611 ³õ°æ
*************************************************/
/*include----------------------------------------*/
#include "..\MCU_DRV\inc\drv_led_gpio.h"

/*define----------------------------------------------------*/
/*µç´Å·§*/
#define LED_PE_PIN  (P_LED_CF_B_BIT|P_LED_CF_G_BIT|P_LED_CF_R_BIT)
#define LED_PC_PIN  (P_LED_RO_B_BIT|P_LED_RO_G_BIT|P_LED_RO_R_BIT|P_LED_WATER_B_BIT)
#define LED_PG_PIN  (P_LED_ERR_G_BIT|P_LED_ERR_B_BIT)
#define LED_PH_PIN  (P_LED_WIFI_B_BIT|P_LED_ERR_R_BIT)
/*function---------------------------------------*/

/*Private function------------------------------*/
/**
*@ Description:ledµÆµÄIO¿Ú³õÊ¼»¯
* @param req - none
* @param ind - none
* @return none
*/
void Led_io_init(void)
{		
	DATAC |= LED_PC_PIN;	//PC.Ô¤¸³Öµ.0xff
	TRISC &= ~LED_PC_PIN;	//GPIO->out (0-out,1-in)

	DATAE |= LED_PE_PIN;	//PE.Ô¤¸³Öµ.0xff 
	TRISE &= ~LED_PE_PIN;	//GPIO->out (0-out,1-in)

	DATAG |= LED_PG_PIN;	//PG.Ô¤¸³Öµ.0xff 
	TRISG &= ~LED_PG_PIN;	//GPIO->out (0-out,1-in)

	DATAH |= LED_PH_PIN;	//PH.Ô¤¸³Öµ.0xff 
	TRISH &= ~LED_PH_PIN;	//GPIO->out (0-out,1-in)	
}










