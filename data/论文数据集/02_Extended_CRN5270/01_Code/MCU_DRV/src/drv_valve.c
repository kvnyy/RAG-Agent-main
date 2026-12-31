/*************************************************
Copyright: chipsun 2020
File name: bump_io.c
Author: 
Version: V00
Description:RO泵和阀IO口的初始化

Others:
Log:20200611 初版
*************************************************/
/*include----------------------------------------*/
#include "..\MCU_DRV\inc\drv_valve.h"

/*define----------------------------------------------------*/
/*电磁阀*/
#define VALVE_PB_PIN  (P_PURE_VALVE_BIT|P_CLEAN_VALVE_BIT|P_VALVE_BUMP_BIT) 
#define VALVE_PA_PIN  (P_VALVE_GAR_BIT|P_VALVE_WAST_BIT)
/*function---------------------------------------*/

/*Private function------------------------------*/
/**
*@ Description:进水阀和泵的IO口初始化
* @param req - none
* @param ind - none
* @return none
*/
void bump_io_init(void)
{
	DATAB &= ~VALVE_PB_PIN;	//PB.预赋值.0xff 
	TRISB &= ~VALVE_PB_PIN;	//GPIO->out (0-out,1-in)
	
	DATAA &= ~VALVE_PA_PIN;	//PA.预赋值.0xff 
	TRISA &= ~VALVE_PA_PIN;	//GPIO->out (0-out,1-in)	
}

