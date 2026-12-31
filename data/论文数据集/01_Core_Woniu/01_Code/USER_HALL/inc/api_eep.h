/**************************************************************************
Copyright	: 
File name	: api_eep.h
Author	 	: 
Version	 	: V0.0
Created Date	：2023/11/16
Function 	: 数据存储处理
Description	: none
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef _API_EEP_H_
#define _API_EEP_H_

#ifdef __cplusplus
extern "C" {
#endif

/*include---------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_it.h"
#include "bf7807amxx_init.h"
#include <string.h>

/*----------------------------------------------------------*/

/*define----------------------------------------------------*/
/*define.typedef-------------------------------*/
/*标志位*/
enum{
	C_SHILDPROTECT_F = 0X01,   	//屏蔽泵超时保护标志位
	C_FIRSTUSER_F = 0X02,      	//首次使用标志位
	C_FORCLRD_F = 0X04,        	//强制冲洗5分钟没完成标志位
	C_SHILDFREQONOFF_F = 0X08, 	//屏蔽泵频繁启停
	C_AUTODISLEDSW_F = 0X10,    //自动息屏标志位
	C_SHILDHOLYCLR_F = 0X20, 	//屏蔽回流冲洗
};

/*------存储地址------*/
/*注意由于单片机的存储按页写16字节的，所以存储的数据不要操作16字节，超过要调整底层*/
enum{
	ADDRE_START1 = 0x00,        // [00] 帧头标识1 (0xAA)
    ADDRE_FLAG,                 // [01] 系统状态标志位
    ADDRE_F1_FLOW_H,            // [02] 流量值1 高字节 CF流量寿命
    ADDRE_F1_FLOW_L,            // [03] 流量值1 低字节
    ADDRE_F2_FLOW_H,            // [04] 流量值2 高字节 RO流量寿命
    ADDRE_F2_FLOW_L,            // [05] 流量值2 低字节
    ADDRE_F1_TIMER_H,           // [06] 时间值1 高字节 CF时间寿命
    ADDRE_F1_TIMER_L,           // [07] 时间值1 低字节
    ADDRE_F2_TIMER_H,           // [08] 时间值2 高字节 RO时间寿命
    ADDRE_F2_TIMER_L,           // [09] 时间值2 低字节
    ADDRE_ALLFLOW_4H,           // [10] 总流量 第4字节(最高)  总纯水量
    ADDRE_ALLFLOW_3H,           // [11] 总流量 第3字节
    ADDRE_ALLFLOW_2H,           // [12] 总流量 第2字节
    ADDRE_ALLFLOW_1H,           // [13] 总流量 第1字节(最低)
    ADDRE_WATERVOLDAILY_H,      // [14] 日用水量 高字节
    ADDRE_WATERVOLDAILY_L,      // [15] 日用水量 低字节
    ADDRE_WATERVOLTATAL_4H,     // [16] 总累计原水量 第4字节
    ADDRE_WATERVOLTATAL_3H,     // [17] 总累计原水量 第3字节
    ADDRE_WATERVOLTATAL_2H,     // [18] 总累计原水量 第2字节
    ADDRE_WATERVOLTATAL_1H,     // [19] 总累计原水量 第1字节
    ADDRE_PURIFIEDTIMETOTAL_H,  // [20] 总制水时间 高字节
    ADDRE_PURIFIEDTIMETOTAL_L,  // [21] 总制水时间 低字节
    ADDRE_UPTIME_H,             // [22] 运行时间 高字节
    ADDRE_UPTIME_L,             // [23] 运行时间 低字节
    ADDRE_USAGECOUNTTOTAL_H,    // [24] 总使用次数 高字节
    ADDRE_USAGECOUNTTOTAL_L,    // [25] 总使用次数 低字节
    ADDRE_USAGECOUNT,           // [26] 日使用次数
    ADDRE_TDSOUT_REF_H,         // [27] 出水TDS校准参数 高字节
    ADDRE_TDSOUT_REF_L,         // [28] 出水TDS校准参数 低字节
    ADDRE_TDSIN_REF_H,          // [29] 原水TDS校准参数 高字节
    ADDRE_TDSIN_REF_L,          // [30] 原水TDS校准参数 低字节
    ADDRE_DRINGKDAILY_H,        // [31] 日饮用水量 高字节
    ADDRE_DRINGKDAILY_L,        // [32] 日饮用水量 低字节
    ADDRE_RESEVE_1,             // [33] 保留字节1
    ADDRE_RESEVE_2,             // [34] 保留字节2
    ADDRE_RESEVE_3,             // [35] 保留字节3
    ADDRE_RESEVE_4,             // [36] 保留字节4
    ADDRE_RESEVE_5,             // [37] 保留字节5
    ADDRE_RESEVE_6,             // [38] 保留字节6
    ADDRE_RESEVE_7,             // [39] 保留字节7
    ADDRE_RESEVE_8,             // [40] 保留字节8
    ADDRE_RESEVE_9,             // [41] 保留字节9
    ADDRE_RESEVE_10,            // [42] 保留字节10
    ADDRE_RESEVE_11,            // [43] 保留字节11
    ADDRE_RESEVE_12,            // [44] 保留字节12
    ADDRE_RESEVE_13,            // [45] 保留字节13
    ADDRE_CHECKSUM,             // [46] 校验和 (从ADDRE_FLAG到ADDRE_RESEVE_13的累加和)
    ADDRE_START2,               // [47] 帧尾标识2 (0x55)
    ADDRE_LEN                   // [48] 帧总长度(无效地址，仅用于定义数组大小)
};

#define EE_STAR1_CODE	0xAA		//协议数据固定码1
#define EE_STAR2_CODE	0x55		//协议数据固定码2

#define C_FLASH_EEP_SIZE	512		// 0.5K

#define C_PAGE_NVR_USER		(4)      	// 存储的页数,BF7807AM NVR->第4页
#define EEPROM_FRAM_LEN		ADDRE_LEN	// 数据帧长度:协议固定码1/data1/data2...datan/checksum/协议固定码2
#define EEPROM_FRAM_NUM_MAX	(C_FLASH_EEP_SIZE/EEPROM_FRAM_LEN)	// Flash_EEP按LEN长度划分成n个帧最大值
/*Global Variable-------------------------------------------*/
extern uint8_t b_Eep_Erase_En;			//flag.erase eeprom EEPROM擦除使能标志 (1=需要擦除整页)
extern uint8_t b_Data_Writer_En;		//flag.writer eeprom EEPROM数据写入使能标志 (1=有待写入数据)
extern uint8_t Eep_Frame_num;			//帧块.编号 当前有效帧块编号 (0 ~ EEPROM_FRAM_NUM_MAX-1)

/*Function declare------------------------------------------*/
/**
 * @brief  从NVR读取一帧有效数据并校验
 * @param  p_read_eep_data: 读取数据的输出缓冲区指针(长度>=EEPROM_FRAM_LEN)
 * @retval 0: 读取失败或校验不通过; 1: 读取成功且数据合法
 */
extern uint8_t Eeprom_Frame_Read(uint8_t *p_read_eep_data);		//Eeprom帧读取数据,并校验数据合法性

/**
 * @brief  向NVR当前帧位置写入一帧数据(含帧头/校验和/帧尾)
 * @param  p_write_eep_data: 待写入数据缓冲区指针(长度>=EEPROM_FRAM_LEN)
 * @retval 无
 */
extern void Eeprom_Frame_Write(uint8_t *p_write_eep_data);		//Eeprom帧写入数据

/**
 * @brief  EEPROM写入协议调度函数(处理擦除/写入时序及帧轮转)
 * @param  p_write_eep_data: 待写入数据缓冲区指针
 * @retval 无
 * @note   需在主循环中周期性调用，配合b_Data_Writer_En和b_Eep_Erase_En标志使用
 */
extern void Eeprom_Writer_Protocol(uint8_t *p_write_eep_data);  //写数据协议

/*----------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

#endif
 

