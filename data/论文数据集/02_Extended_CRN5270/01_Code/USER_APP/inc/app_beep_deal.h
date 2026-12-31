/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2020
File name	: app_beep_deal.h
Author	 	: »ÆÐ¡ÑÒ
Version	 	: V0.2
Created Date	£º2021/01/14
Function 	: ·äÃùÆ÷Ãù½ÐÉù
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _APP_BEEP_DEAL_H_
#define _APP_BEEP_DEAL_H_

/*include---------------------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*----------------------------------------------------------*/

/*define----------------------------------------------------*/

/*Global Variable-------------------------------------------*/

/*Function declare------------------------------------------*/
void Buzz_Drv_mainloop(void);			//·äÃùÆ÷Ãù½ÐÇý¶¯
void BuzzConfig_fun(uint8_t beeon_t,uint8_t beeoff_t,uint8_t bee_count);	//·äÃùÆ÷ÅäÖÃ³ÌÐò

/*----------------------------------------------------------*/

#endif
