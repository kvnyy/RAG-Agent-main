/**************************************************************************
Copyright	: Chipsun CO.,Ltd 2021
File name	: BF7615BM_2BusRegister.h
Author	 	: 黄小岩
Version	 	: V0.0
Created Date	：2021/02/03
Function 	: 芯片2级总线地址定义
Description	: BYD芯片.BF7615BM总线地址定义
***************************************************************************/
/*-------------------------------------------------------------------------/
Version Record:
Update List:	V0.0 2021/02/03 (黄小岩)
1.初始模板版本创建
2.2级总线地址定义,读写权限,复位值.
**------------------------------------------------------------------------*/

/*Define to prevent recursive inclusion---------------------*/
#ifndef __BF7615CM_2BUSREGISTER_H__
#define __BF7615CM_2BUSREGISTER_H__

/* ----------------Secondary bus register------------------ */
//二级总线访问地址
//0x96  REG_ADDR  <6:0> REG_ADDR  RW 二级总线地址配置寄存器  0x00
//0x97  REG_DATA  <7:0> REG_DATA  RW 二级总线数据读写寄存器  0x00

//	name			addr	r/w/o.reset	notes
#define CFG0_REG		0x00	// R.0xFF  配置字寄存器 0
#define CFG1_REG		0x01	// R.0xFF  配置字寄存器 1
#define CFG2_REG		0x02	// R.0xFF  配置字寄存器 2
#define CFG3_REG		0x03	// R.0xFF  配置字寄存器 3
#define CFG4_REG		0x04	// R.0xFF  配置字寄存器 4
#define CFG5_REG		0x05	// R.0xFF  配置字寄存器 5
#define CFG6_REG		0x06	// R.0xFF  配置字寄存器 6
#define CFG7_REG		0x07	// R.0xFF  配置字寄存器 7
#define CFG8_REG		0x08	// R.0xFF  配置字寄存器 8
#define CFG9_REG		0x09	// R.0xFF  配置字寄存器 9
#define CFG10_REG		0x0A	// R.0xFF  配置字寄存器 10
#define CFG11_REG		0x0B	// R.0xFF  配置字寄存器 11
#define CFG12_REG		0x0C	// R.0xFF  配置字寄存器 12
#define CFG13_REG		0x0D	// R.0xFF  配置字寄存器 13
#define RST_STAT		0x0F	//RW.rst_state  复位标志寄存器
//[上电复位:rst_state为0x02;其它模式复位:rst_state对应的复位标志位为1,其它复位标记保持原来状态]

#define PU_PA			0x17	//RW.0x00  PA 口上拉电阻控制寄存器
#define PU_PB			0x18	//RW.0x00  PB 口上拉电阻控制寄存器
#define PU_PC			0x19	//RW.0x00  PC 口上拉电阻控制寄存器
#define PU_PE			0x1B	//RW.0x00  PE 口上拉电阻控制寄存器
#define PU_PF			0x1C	//RW.0x00  PF 口上拉电阻控制寄存器
#define PU_PG			0x1D	//RW.0x00  PG 口上拉电阻控制寄存器
#define PU_PH			0x1E	//RW.0x00  PH 口上拉电阻控制寄存器
#define LCD_IO_SEL_1		0x1F	//RW.0x00  LCD_SEG0-7 口选择配置寄存器

#define LCD_IO_SEL_2		0x20	//RW.0x00  LCD_SEG8-15 口选择配置寄存器
#define LCD_IO_SEL_3		0x21	//RW.0x00  LCD_SEG16-23 口选择配置寄存器
#define LCD_IO_SEL_4		0x22	//RW.0x00  LCD_SEG24-27 口选择配置寄存器
#define COM_IO_SEL		0x23	//RW.0x00  COM 选择配置寄存器
#define SEG_IO_SEL		0x24	//RW.0x00  LED_SEG0-7 口选择配置寄存器
#define ODRAIN_EN		0x25	//RW.0x00  PC4/5/PE4/5 开漏输出使能寄存器
#define SNS_IO_SEL1		0x26	//RW.0x00  SENSOR 口 7-0 选择使能寄存器
#define SNS_IO_SEL2		0x27	//RW.0x00  SENSOR 口 15-8 选择使能寄存器
#define SNS_IO_SEL3		0x28	//RW.0x00  SENSOR 口 23-16 选择使能寄存器
#define SNS_IO_SEL4		0x29	//RW.0x00  SENSOR 口 31-24 选择使能寄存器
#define ADC_IO_SEL0		0x2A	//RW.0x00  ADC 功能选择寄存器0
#define SNS_ANA_CFG		0x2B	//RW.0x2F  触摸按键模拟配置寄存器
#define SEL_LVDT_VTH		0x2C	//RW.0x00  LVDT 阈值选择寄存器
#define PD_ANA			0x2D	//RW.0xFF  模拟模块开关寄存器

#define IDLE_WAKE_CFG		0x30	//RW.0x0F  系统唤醒配置寄存器
#define LED_DRIVE		0x31	//RW.0x00  LED 口驱动能力配置寄存器
#define ADC_CFG_SEL		0x32	//RW.0x00  ADC 配置寄存器
#define PWM_IO_SEL		0x33	//RW.0x00  PWM 端口选择寄存器
#define PERIPH_IO_SEL1		0x34	//RW.0x10  外部端口功能选择寄存器 1
#define PERIPH_IO_SEL2		0x35	//RW.0x00  外部端口功能选择寄存器 2
#define PERIPH_IO_SEL3		0x36	//RW.0x00  外部端口功能选择寄存器 3
#define PERIPH_IO_SEL4		0x37	//RW.0x00  外部端口功能选择寄存器 4
#define PERIPH_IO_SEL5		0x38	//RW.0x00  外部端口功能选择寄存器 5
#define EXT_INT_CON1		0x39	//RW.0x55  外部中断配置寄存器 1
#define EXT_INT_CON2		0x3A	//RW.0x01  外部中断配置寄存器 2
#define SPI_TX_START_ADDR	0x3E	//RW.0x00  SPI 高速模式发送缓存首地址
#define SPI_RX_START_ADDR	0x3F	//RW.0x00  SPI 高速模式接收缓存首地址

#define SPI_NUM_L		0x40	//RW.0x00  SPI 高速模式数据缓存地址个数低8位
#define SPI_NUM_H		0x41	//RW.0x00  SPI 高速模式数据缓存地址个数高4位
#define ADC_CFG_SEL1		0x42	//RW.0x02  ADC 比较器失调消除选择寄存器

#define IIC_FIL_MODE		0x50	//RW.0x02  IIC 滤波选择寄存器
#define SNS_IO_SEL5		0x51	//RW.0x00  SENSOR 口 39-32 选择使能寄存器
#define SNS_IO_SEL6		0x52	//RW.0x00  SENSOR 口 47-40 选择使能寄存器
#define ADC_IO_SEL1		0x53	//RW.0x00  ADC 选择使能寄存器
#define ADC_IO_SEL2		0x54	//RW.0x00  ADC 选择使能寄存器
#define ADC_IO_SEL3		0x55	//RW.0x00  ADC 选择使能寄存器
#define ADC_IO_SEL4		0x56	//RW.0x00  ADC 选择使能寄存器
#define ADC_IO_SEL5		0x57	//RW.0x00  ADC 选择使能寄存器
#define LED_IO_START	0x58	//RW.0x00  LED 扫描起始寄存器
#define PWM_IO_SEL1		0x59	//RW.0x00  PWM 端口选择寄存器1
#define FLASH_BOOT_EN		0x5A	//RO.0x00  BOOT 模式状态寄存器
#define EEP_SELECT		0x5B	//RW.0x00  EEP NVR/main block 选择寄存器

#define PWM0_POLA_SEL	0x60	//RW.0x00  PWM0 极性选择寄存器
#define PWM1_POLA_SEL	0x61	//RW.0x00  PWM1 极性选择寄存器
#define XTAL_CLK_SEL	0x63	//RW.0x00 晶振频率选择寄存器
#define SEL_SEN_SR_I	0x64	//RW.0x00 保留
#define SEL_LVDT_DELAY	0x65	//RW.0x00 LVDT 延时控制寄存器
#define BOR_SEL	0x66	//RW.0x00 LVDT BOR 控制寄存器
#define UART_BD_EXT	0x67	//RW.0x00 LVDT BOR UART0/1/2 波特率配置扩展位寄存器
#define SPI_IO_SEL	0x68	//RW.0x00 LVDT BOR SPI 通信口选择寄存器
#define SPI_MCLK_MOD	0x69	//RW.0x00 LVDT BOR SPI SPI 主机模式接收器时钟选择寄存器
#define BOOT_CMD		0x6A	//RW.0x00  程序空间跳转指令寄存器
#define ROM_OFFSET_L		0x6B	//RO.0x00  CODE 区域的地址偏移量低 8 位
#define ROM_OFFSET_H		0x6C	//RO.0x00  CODE 区域的地址偏移量高 8 位

/*------2级总线访问.定义------*/
/* Touch_MCU_Init.h 已有定义
 * Write_REG(reg_addr,reg_data)		//指定地址.写入
 * Read_REG(reg_addr,reg_data)		//指定地址.回读
 * REG_SET(reg_addr,reg_data)		//指定地址.set
 * REG_CLR(reg_addr,reg_data)		//指定地址.clr
*/

#define BUS2_ADDR_SET(reg_addr)		REG_ADDR = reg_addr	//2级总线映射地址.设置
#define BUS2_DATA_WRITE(reg_data)	REG_DATA = reg_data	//2级总线映射寄存器.写入数据
#define BUS2_DATA_READ(reg_data)	reg_data = REG_DATA 	//2级总线映射寄存器.读取数据

#define BUS2_REG_WRITE(reg_addr,reg_data)	{REG_ADDR = reg_addr;REG_DATA = reg_data;}	//指定地址.写入
#define BUS2_REG_READ(reg_addr,reg_data)	{REG_ADDR = reg_addr;reg_data = REG_DATA;}	//指定地址.回读
#define BUS2_REG_SET(reg_addr,reg_data)		{REG_ADDR = reg_addr;REG_DATA |= reg_data;}	//指定地址.set
#define BUS2_REG_CLR(reg_addr,reg_data)		{REG_ADDR = reg_addr;REG_DATA &= ~reg_data;}	//指定地址.clr

/*----------------------------*/

/*----------------------------------------------------------*/

#endif
