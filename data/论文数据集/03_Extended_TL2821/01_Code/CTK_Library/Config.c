#include ".\CTK_Library\Config.h"
#if SNS_NUM

unsigned char code 	SNS[26]	={SCAN_00,SCAN_01,SCAN_02,SCAN_03,SCAN_04,SCAN_05,SCAN_06,SCAN_07,SCAN_08,SCAN_09,SCAN_10,SCAN_11,SCAN_12,SCAN_13,SCAN_14,SCAN_15,SCAN_16,SCAN_17,SCAN_18,SCAN_19,SCAN_20,SCAN_21,SCAN_22,SCAN_23,SCAN_24,SCAN_25};
unsigned int 	code  FTH[26]	={FTH00,FTH01,FTH02,FTH03,FTH04,FTH05,FTH06,FTH07,FTH08,FTH09,FTH10,FTH11,FTH12,FTH13,FTH14,FTH15,FTH16,FTH17,FTH18,FTH19,FTH20,FTH21,FTH22,FTH23,FTH24,FTH25};
unsigned int 	code 	PUIV[26]={PUIV00,PUIV01,PUIV02,PUIV03,PUIV04,PUIV05,PUIV06,PUIV07,PUIV08,PUIV09,PUIV10,PUIV11,PUIV12,PUIV13,PUIV14,PUIV15,PUIV16,PUIV17,PUIV18,PUIV19,PUIV20,PUIV21,PUIV22,PUIV23,PUIV24,PUIV25};

unsigned char xdata pull_i_step[SNS_NUM] 	= {7};
unsigned int 	xdata pull_i_value[SNS_NUM] = {300};
unsigned char xdata sensor_open[SNS_NUM] 	= {0};



//-----------------------------------------------------------------//
//函数名称： void CTK_Set_Para(void)
//函数功能： 设置CTK扫描参数及基线更新参数
//输入参数： 无
//输出参数： 无
//返 回 值： 无
//-----------------------------------------------------------------//
void CTK_Set_Para(void)
{

		unsigned char i = 0;

		for (i = 0; i < SNS_NUM; i++)
		{
			open_sns |= ((ulong)0x01)<<SNS[i];
			sensor_open[i] = SNS[i];
			pull_i_value[i] = PUIV[i];
			//初始化电流源参数
			raw_data[i] = 0;
			n_base_line[i] = base_line[i] = 0x0001;
			
		}
	
}
#endif