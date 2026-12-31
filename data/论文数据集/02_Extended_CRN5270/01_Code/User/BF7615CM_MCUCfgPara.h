/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: BF7615BM_MCUCfgPara.h
Author	 	: 
Version	 	: V0.0
Created Date	：2022/02/16
Function 	: 芯片一些通用模块的参数设定
Description	: BYD芯片.BF7615BM一些模块的通用设置
***************************************************************************/

/*Define to prevent recursive inclusion---------------------*/
#ifndef __BF7615CM_MCUCFGPARA_H__
#define __BF7615CM_MCUCFGPARA_H__

/*--------------UART CFG----------------------------------------------------*/
#define UART_BD_EXT_EN		0	//波特率配置扩展位寄存器 1:波特率模数除数扩展到12位，0:不扩展
#define UART_BD_EXT_SET(x) {REG_ADDR = 0x67;REG_DATA &= ~(0x01);REG_DATA |= (0x01&(x<<0));}//波特率配置扩展位选择:1:选择波特率模数扩展至12位,0:选择波特率模数不扩展

#define CFG_BUSCLK    24   // BUSCLK频率
#define _CFG_BUSCLK (CFG_BUSCLK * 1e6)
#define M_HEX_OF_BR(br)  (_CFG_BUSCLK/(16.0*br))




#endif


