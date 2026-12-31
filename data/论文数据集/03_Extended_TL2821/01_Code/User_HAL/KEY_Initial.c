///****************************************************************************************************************
//  * @file    KEY.c
//  * @attention
//  * (c)Copyright  chipsum CO.,Ltd 2019
//  * ALL RIGHTS RESERVED
//  * Discribe: 
//  *
//  * Author  : 
//  * Compiler: Keil 5
//  * Update List:
//  *
//****************************************************************************************************************/
#include ".\CTK_Library\Config.h"
//*****************************************************************************************************************	
#include "User_HAL/User_HAL_H/00_User_HAL.h"
	
//***************************************************************************************************************** 

//***************************************************************************************************************** 
//	#define NK 	0x00000000
//	#define K0 	0x00000001
//	#define K1 	0x00000002
//	#define K2 	0x00000004
//	#define K3 	0x00000008
//	#define K4 	0x00000010
//	#define K5 	0x00000020
//	#define K6 	0x00000040
//	#define K7 	0x00000080
//	#define K8 	0x00000100
//	#define K9 	0x00000200
//	#define K10 0x00000400
//	#define K11 0x00000800
//	#define K12 0x00001000
//	#define K13 0x00002000
//	#define K14 0x00004000
//	#define K15	0x00008000
//	#define K16	0x00010000
//	#define K17	0x00020000
//	#define K18	0x00040000
//	#define K19	0x00080000 
//	#define K20	0x00100000
//	#define K21	0x00200000
//	#define K22	0x00400000
//	#define K23	0x00800000 
//	#define K24	0x01000000
//	#define K25	0x02000000


//***************************************************************************************************************** 
#define POWER_KEY  						K6       	 		//POWER按键  
#define SLEEP_KEY  						K7       	 		//SLEEP按键  
#define AUTO_KEY  						K8       	 		//AUTO按键  
#define SPEED_KEY  						K9       	 		//SPEED按键  

//***************************************************************************************************************** 
//2个复合按键 

#define POWER_SPEED_KEY				(POWER_KEY | SPEED_KEY)		//POWER按键 + SPEED按键



 
//*****************************************************************************************************************
//	*@ Description:GetkeyValue_fun 扫描并返回按键值
//	* @param req - none
//	* @param ind - none.
//	* @return 按键值
//*****************************************************************************************************************
KEY_VALUE_T GetkeyValue_fun(void)
{	
	xdata uint16_t  keyvalue_temp;
	keyvalue_temp = KEYVALUE_NO_KEY;		
	
#if (TRACEMODE == FALSE)	
	#if SNS_NUM 
	
		 if (keys_flag == POWER_KEY)
		 {
				keyvalue_temp = KEYVALUE_POWER_KEY;				 
		 }

		 else if (keys_flag  ==  SLEEP_KEY)
		 {
			 keyvalue_temp = KEYVALUE_SLEEP_KEY;
		 }
		 else if (keys_flag  ==  AUTO_KEY)
		 {
			 keyvalue_temp = KEYVALUE_AUTO_KEY;
		 }
		 else if (keys_flag  ==  SPEED_KEY)
		 {
			 keyvalue_temp = KEYVALUE_SPEED_KEY;
		 }
		 else if (keys_flag  ==  POWER_SPEED_KEY)
		 {
			 keyvalue_temp = KEYVALUE_POWER_SPEED_KEY;
		 }
		 
		 
		 
//		 }		

	#endif
		
 #endif
	
	return keyvalue_temp;
}

	
	
	
	
	
	
	
	