#include ".\CTK_Library\Config.h"

#if SNS_NUM
uchar Sns_Count = 0;
unsigned char xdata touch_confirm_count[SNS_NUM] = {0};
unsigned char xdata touch_left_count[SNS_NUM] = {0};

unsigned char xdata over_p_noise_count[SNS_NUM] = {0};
unsigned char xdata under_p_noise_count[SNS_NUM] = {0};
unsigned char xdata over_n_noise_count[SNS_NUM] =  {0};
unsigned char xdata under_n_noise_count[SNS_NUM] = {0};
unsigned char xdata under_2n_noise_count[SNS_NUM] = {0};
unsigned char xdata n_base_line_reno_count[SNS_NUM] = {0};

#if UN_NORMAL_CHECK
		unsigned char xdata un_normal_count = 0;
		unsigned char xdata un_normal_recover_count = 0;
		bit un_normal_flag = 0;
		unsigned long xdata adjust_flag = 0;


//-----------------------------------------------------------------//
//函数名称： void Rawdata_Un_Normal(uchar sns_num)
//函数功能： Rawdata异常判断，注：不能识别所有异常情况，此功能根据实际项目情况添加。
//输入参数： uchar sns_num：通道索引
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void Rawdata_Un_Normal(uchar sns_num)
{
	if(un_normal_flag == 0)
	{
			if(raw_data[sns_num] >= (((unsigned long)(((unsigned long)0x0001)<<(((SNS_SCAN_CFG3>>4)&0x07) + 9)))*8/10))	
			{
					
					un_normal_count++;
					if(un_normal_count >= UN_NORMAL_MAX_COUNT)
					{
							un_normal_count = 0;
							if(un_normal_recover_count < UN_NORMAL_RECOVER_MAX_COUNT)//允许异常判断恢复un_normal_recover_max_count次
							{

									EA = 0;											//关总中断
									adjust_done_flag = 0;
									un_normal_recover_count++;
									CTK_IE_SET;
									CTK_ADDR_SET(sensor_open[0]);
									CTK_START;
									EA = 1;											//开总中断

							}
					}
			}
		
	}	

}
#endif

#endif

//-----------------------------------------------------------------//
//函数名称： void BF7612CMXXX_Set_Touch_Flag(void)
//函数功能： 触摸判断并置位或者清除触摸标志位
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void BF7612CMXX_Set_Touch_Flag(void)
{	
	uchar i = 0,j = 0;	
	
	WDT_CTRL = 7;	//清看门狗。
	
	#if SNS_NUM	

		#if (IDLE_MODE == 1)
		if(parallel_mode == 0)
		{
			if(ctk_circle_done == 1)//中断模式
			{
				ctk_circle_done = 0;
				CTK_IE_CLR;//关CTK中断
			
				for(Sns_Count = 0; Sns_Count < SNS_NUM; Sns_Count++)
				{
					if(SNS[Sns_Count] != 255)
					{
						
						CTK_SNS_Renovate(Sns_Count,FTH[SNS[Sns_Count]]);
						
						#if TRACEMODE
						
							if(keys_flag & ((long)0x01 << SNS[Sns_Count]))
							{
								keys_flag_Tracemode |= ((long)0x01 << Sns_Count);
							}
							else
							{
								keys_flag_Tracemode &= ~((long)0x01 << Sns_Count);
							}
						
						#endif
						
						#if UN_NORMAL_CHECK
							Rawdata_Un_Normal(Sns_Count);
						#endif
					}
					
				}
				CTK_IE_SET;//开CTK中断
			}
		}
		else
		{
				
				Idle();
					
		}
		#else
		
			
		if(ctk_circle_done == 1)//中断模式
		{
			ctk_circle_done = 0;
			CTK_IE_CLR;//关CTK中断

			for(Sns_Count = 0; Sns_Count < SNS_NUM; Sns_Count++)
			{
				if(SNS[Sns_Count] != 255)
				{
					
					CTK_SNS_Renovate(Sns_Count,FTH[SNS[Sns_Count]]);
				
					#if TRACEMODE
						if(keys_flag & ((long)0x01 << SNS[Sns_Count]))
						{
							keys_flag_Tracemode |= ((long)0x01 << Sns_Count);
						}
						else
						{
							keys_flag_Tracemode &= ~((long)0x01 << Sns_Count);
						}
					#endif
					
					#if UN_NORMAL_CHECK
						Rawdata_Un_Normal(Sns_Count);
					#endif
				}
				
			}
			CTK_IE_SET;//开CTK中断
		}
			
		#endif
	#endif
	
	#if (SLEEP_MODE == 1)
		Sleep();
	#endif
		
}	
