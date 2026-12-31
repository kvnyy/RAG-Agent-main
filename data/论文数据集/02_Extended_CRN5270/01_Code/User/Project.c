#include "Config.h"
/****************************************************************/
//参考范例：Project.c和Project.h
/****************************************************************/
bit IsTouch = 0;
uchar xdata Key_Data = 0x00;


/**
* @fn void Project(void)
* @brief 项目项目功能函数
* @param 无
* @retval 无
*/
void Project(void)//范例
{
	
	#if SNS_NUM
		if((keys_flag_l != 0) || (keys_flag_h != 0))
		{
				if(IsTouch == 0)
				{
					IsTouch = 1;
					//按键处理
					if(keys_flag_l == 0x00000001)
					{
						Key_Data = 0x01;
					}
				}
				
		}
		else
		{
			
				if(IsTouch == 1)
				{
					IsTouch = 0;
				}
		}
	#endif
		
	
}