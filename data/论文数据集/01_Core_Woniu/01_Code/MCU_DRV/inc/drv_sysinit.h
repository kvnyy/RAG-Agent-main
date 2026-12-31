/**************************************************************************
 * Copyright	: Chipsun CO.,Ltd 2024
 * File name	: drv_sysinit.h
 * Author	 	: 
 * Version	 	: V0.1
 * Created Date	: 2024/09/30
 * Function 	: 初始化各功能模块/变量
 * Description	: none
***************************************************************************/
#ifndef _DRV_SYSINIT_H_
#define _DRV_SYSINIT_H_

#ifdef __cplusplus
extern "C" {
#endif

/*include---------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_it.h"
#include "bf7807amxx_init.h"
#include <string.h>


/*define----------------------------------------------------*/


/*Function declare------------------------------------------*/
extern	void MCU_init(void);			// MCU.系统参数初始化
extern	void Module_init(void);			// 初始化.各功能模块/变量



#ifdef __cplusplus
}
#endif

#endif


