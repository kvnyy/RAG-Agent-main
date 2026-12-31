/*************************************************
Copyright: chipsun 2020
File name: HighLowPresure.h
Author: 
Version: V00
Description:RO机高低压开关的判断

Others:
Log:20200611 初版
*************************************************/
#ifndef HIGHLOWPRESURE_H
#define HIGHLOWPRESURE_H

/*include---------------------------------------*/
#include <dataconfig.h>
#include <datatype.h>
/*define----------------------------------------*/
/*高低压开关*/
#define P_HIGHTSW_CHK	PB4			//
#define P_HW_PRESS_BIT BIT4		//

//#define P_LOWSW_CHK	PB4			  //
//#define P_LW_PRESS_BIT BIT4		//

/*globle variable-------------------------------*/

/*function--------------------------------------*/
void H_L_PresureSW_IO_init(void);     

#endif





