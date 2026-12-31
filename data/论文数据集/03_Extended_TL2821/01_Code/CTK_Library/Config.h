#ifndef __CONFIG_H__
#define __CONFIG_H__

typedef unsigned char uchar;
typedef unsigned int  uint;
typedef unsigned long ulong;
typedef unsigned char BYTE;

#define TRUE  1
#define FALSE 0

#define OPEN  1
#define CLOSE 0

#define CHIPTYPE   TRUE

#define CHIP_BF7612CMXX (CHIPTYPE == BF7612CMXX)
#define BF7612CMXX TRUE	 			 

/*******************************配置部分*******************************************/
#define TRACEMODE  	FALSE		//TRUE: 调试模式;FALSE: 工作模式
#define CH_MAX 			4			//1~26：配置最大按键扫描数
#define SNS_NUM 	 	4				//CH_MAX	//CH_MAX:配置最大按键扫描数
#define CTK_RESO		5				//0~7 CTK电容扫描分辨率，计数器位数：(CFG_CTK_RESOLUTION+9)位。
#define CTK_DS			1				//检测速度0:24MHz,1:12MHz,2:6MHz,3:4MHz
#define CTK_PRS			62			//PRS(充放电频率) = 48/2/(x+4)；x = 56时，PRS(充放电频率) = 400K；x = 62(正态)或63(均匀)，PRS(充放电频率) = (1~1.5~3)MHz。26--800KHz,20--1MHz,12--1.5MHz,8--2MHz
#define CTK_RB 			4				//选择RB电阻大小0:10K,1:20K,2:30K,3:40K,4:60K,5:80K,6:150K,7:300K。
#define CTK_REF 		5				//参考电压(0:1.5V),(1:2.1V),(2:2.5V),(3:2.8V),(4:3.2V),(5:3.5V),(6:3.8V),(7:4.2V);注：VCC-VTH>0.5V

#define ADJUST_STE 	0				//自适应步进
#define ADJUST_LINE ((uint)(0x0001<<(CTK_RESO + 8)))//自适应目标线(建议设置在最大分辨率计数的50%~70%)


#define CS_SW					0	//CS开关1为开；0为关，使用"MCU04_CS_DataDeal_V1.0"库时CS_SW = 1;开启后按键响应速度有所下降。
#define CS_NOISE 			500//CS噪声判断值
#define CS_FTH_RATE		15//当Data_Deal()返回值>CS_NOISE时,手指阈值比例;例：CS_FTH_RATE=10时，FingerThreshold = CS_FTH_RATE*FingerThreshold/10
#define FTHD_HY_RATE	10//CS_SW = 1时，FTH迟滞比例，当手指按下时，FHT按照 FingerThreshold = FTHD_HY*FTH/10


#define ADJUST_PARA_LINE ((uint)(0x0001<<(CTK_PARA_RESO + 8)))//自适应目标线(建议设置在最大分辨率计数的50%~70%)
#define FTH_PARA 				300//并联模式手指阈值
#define CTK_PARA_RESO		5	//0~7 CTK电容扫描分辨率，计数器位数：(CFG_CTK_RESOLUTION+9)位。
#define CTK_PARA_PRS		62//并联模式PRS(充放电频率) = 48/2/(x+4)；x = 56时，PRS(充放电频率) = 400K；x = 62(正态)或63(均匀)，PRS(充放电频率) = (1~1.5~3)MHz。26--800KHz,20--1MHz,12--1.5MHz,8--2MHz
#define CTK_PARA_RB 		4	//选择RB并联模式电阻大小0:10K,1:20K,2:30K,3:40K,4:60K,5:80K,6:150K,7:300K。
#define CTK_PARA_REF 		5//并联模式参考电压(0:1.5V),(1:2.1V),(2:2.5V),(3:2.8V),(4:3.2V),(5:3.5V),(6:3.8V),(7:4.2V);注：VCC-VTH>0.5V
#define PAR_NnoiseRenMaxCnt 20		//并联模式负噪声更新判断次数
#define PAR_PnoiseRenMaxCnt 20		//并联模式正噪声更新判断次数


#define TK_LEFT_COUNT 			2						//手指离开判断次数；

#define	LONG_KEY_COUNT  		15000				//定时器0开启1ms定时，长按键清除判断次数,1000为1S,0为取消长按键判断功能

#define TK_EOT 							0						//超过eot*fht消顶,0时取消消顶

// 2*(CTK_RESO+9)次方 * SNS_NUM * TK_COMFIRM_COUNT/CTK_DS = 2的14次方 * 10个按键 * 5/12M = 65ms （10个按键默认参数 ，短按有效约为65ms）
#define	TK_COMFIRM_COUNT  	2						//手指触摸确认次数；			


#define KEYS_RENOVATE_FLAG 					0xFFFFFFFF	//0xFFFFFFFF;//0xFFFFFFFF//0x00000000;//按键基线更新屏蔽标志1：开启基线更新；0：关闭基线更新		
#define RENOVATE_FTH_RATE 					7						//按键手指阈值= fht*RENOVATE_FTH_RATE/10		
#define RENOVATE_NTH_RATE						4						//按键基线更新噪声阈值= fht*RENOVATE_NTH_RATE/10	
#define TK_RATE_HY  								6						//有按键按下时手指阈值FingerThreshold = FingerThreshold*TK_RATE_HY/10;

#define OVER_P_NOISE_MAX_COUNT			30				//按键基线更新differ>=正噪声计数,更新基线，值越小，基线更新越快
#define UNDER_P_NOISE_MAX_COUNT			5					//按键基线更新differ<=正噪声计数,更新基线，值越小，基线更新越快
#define OVER_N_NOISE_MAX_COUNT			5					//按键基线更新differ>=负噪声计数,更新基线，值越小，基线更新越快	
#define	UNDER_N_NOISE_MAX_COUNT			30				//按键基线更新differ<=负噪声计数,更新基线，值越小，基线更新越快
#define	UNDER_2N_NOISE_MAX_COUNT		5					//按键基线更新differ<=负噪声计数,更新基线，值越小，基线更新越快
#define UNDER_N											5					//按键基线更新differ<=-(differ*UNDER_N)倍数

#define RENOVATE_MODE 							0						//基线更新模式：0:常规模式；1：防水模式

#define MULTI_KEY_MAX_COUNT					5						//多按键消除判断个数，等于0时无多按键判断
#define MULTI_KEY_RST_COUNT					30					//多按键计数判断基线复位;	


#if (RENOVATE_MODE == 1)
#define RENOVATE_MODE1_FTH_RATE 		6						//RENOVATE_MODE = 1时,mode_flag对应的按键置位时，手指阈值= fht*renovate_mode1_fth_rate/10
#define WATER_FLOW_LEFT_MAX_COUNT		50					//RENOVATE_MODE = 1时,溢水离开判断次数;
#define WATER_FLOW_MAX_COUNT				2						//RENOVATE_MODE = 1时,溢水判断个数;	
#define WATER_FLOW_RST_COUNT				30					//RENOVATE_MODE = 1时,溢水计数判断基线复位;
#define WATER_FLOW_RATE							6						//RENOVATE_MODE = 1时,溢水判断比例,(((long)n_base_line[i] - (long)base_line[i])) > (renovate_water_flow_rate*FingerThreshold/10)的个数大于2时为溢水。
#define N_BASE_LINE_RENO_MAX_COUNT	30						//RENOVATE_MODE = 1时,n_base_line基线更新判断次数；
#endif

/*************电流源手动设置,默认300********/
#define PUIV00 300
#define PUIV01 300
#define PUIV02 300
#define PUIV03 300
#define PUIV04 300
#define PUIV05 300
#define PUIV06 300
#define PUIV07 300
#define PUIV08 300
#define PUIV09 300
#define PUIV10 300
#define PUIV11 300
#define PUIV12 300
#define PUIV13 300
#define PUIV14 300
#define PUIV15 300
#define PUIV16 300
#define PUIV17 300
#define PUIV18 300
#define PUIV19 300
#define PUIV20 300
#define PUIV21 300
#define PUIV22 300
#define PUIV23 300
#define PUIV24 300
#define PUIV25 300


/***通道开启： SCAN_XX:0~25,SCAN_00~SCAN_SNS_NUM有效，SCAN_00不能为255***/
#define SCAN_00 6
#define SCAN_01 7
#define SCAN_02 8
#define SCAN_03 9

#define SCAN_04 4
#define SCAN_05 5
#define SCAN_06 6
#define SCAN_07 7

#define SCAN_08 9
#define SCAN_09 16


#define SCAN_10 10
#define SCAN_11 11

#define SCAN_12 12
#define SCAN_13 13
#define SCAN_14 14
#define SCAN_15 15

#define SCAN_16 16
#define SCAN_17 17
#define SCAN_18 18
#define SCAN_19 19

#define SCAN_20 20
#define SCAN_21 21
#define SCAN_22 22
#define SCAN_23 23

#define SCAN_24 24
#define SCAN_25 25




/***通道开启： SCAN_XX:0~25,SCAN_00~SCAN_SNS_NUM有效***/

/*******************手指阈值设置与芯片引脚SNSXX对应********/
#define FTH00 270
#define FTH01 270
#define FTH02 270
#define FTH03 270
#define FTH04 270
#define FTH05 270
#define FTH06 270
#define FTH07 270
#define FTH08 300
#define FTH09 270
#define FTH10 300
#define FTH11 300
#define FTH12 300
#define FTH13 300
#define FTH14 300
#define FTH15 300
#define FTH16 270
#define FTH17	300
#define FTH18 300
#define FTH19 300
#define FTH20 300
#define FTH21 300
#define FTH22 300
#define FTH23 300
#define FTH24 300
#define FTH25 300


#define UN_NORMAL_CHECK 						0 					//Rawdata 导常判断 1为开，0为关,注:不能识别所有异常

#if UN_NORMAL_CHECK
#define UN_NORMAL_MAX_COUNT					3						//Rawdata>=分辨率最大计数的80%时异常判断次数
#define UN_NORMAL_RECOVER_MAX_COUNT	3						//判断Rawdata异常时允许适应次数,
#endif



/*******************************配置部分*******************************************/


#include ".\CTK_Library\BF7612CMXX\BF7612CMXX.H"
#include ".\CTK_Library\Touch_MCU_Init.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_CTK.H"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_TK.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_Timer.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_UART.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_INT.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_IIC.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_PWM.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_LVDT.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_ADC.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_LED.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_Idle.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_Sleep.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API_EEP.h"
#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_API.h"
#include ".\Project\Project.h"
#include "absacc.h"
#include "intrins.h"
#include "stdlib.h"


	#if (CS_SW == 1)
		#include ".\CTK_Library\BF7612CMXX_Lib\DataDeal.h"
	#endif

#if (TRACEMODE == TRUE)
	#include ".\CTK_Library\BF7612CMXX\BF7612CMXX_TraceMode.h"
#endif



#endif  
