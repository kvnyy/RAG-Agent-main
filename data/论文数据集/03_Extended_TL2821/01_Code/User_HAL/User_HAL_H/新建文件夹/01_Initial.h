//*********************************************************************************************************************************************	
// File   :  01_Initial.h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
//*********************************************************************************************************************************************	
#ifndef Initial_H_
#define Initial_H_

/***********************************************************************************************************************************************	
描述:	Keil编译器关于SNC51定义说明	
注意:	1.创建工程时，系统会提示导入STARTUP.A51
			2.需要手动导入OPTION_SN8F570X.A51(c:\Keil_v5.org\C51\INC\SONIX\OPTION_SN8F570X.A51)
			3.清除内部RAM：点选STARTUP.A51中
				1.IDATALEN=0x100(修改0x80改为0x100)
				2.XDATA START =待清除的外部RAM起始地址
				3.XDATALEN = 待清除的外部RAM长度
			4.设置菜单->Edit->Configuration->Encoding->Chinses GB2312（设定文本格式）
			5.设置菜单->Project->Option for Target->Target  ->Xtal=32.0MHz（设定频率）
																						->Output ->Creat Hex File(创建烧入文件HEX)
																						->User   ->After build -> Run #1 ->  < HexConvert $D "#H" >    (创建校验码)
				  																	->C51    ->include paths(包含文件夹)
																						->Debug  ->User ->SN-Link Debugger（连接仿真器）
																												    ->run to main（入口地址）
																						->Utilitie->SN-Link Debugger（连接仿真器）
																											->Updata Target before Debugging（仿真前升级目标设备）
				6.数据划定：
						data (内部RAM，直接寻址低128字节，00H-7FH)
						SFR （内部RAM，直接寻址高128字节，80H-FFH，特殊寄存器）						
						idata(内部RAM，间接寻址全256字节, 00H-FFH)
						bdata(内部RAM，可寻位，20H-2FH)
						xdata(外部RAM，间接寻址64K，		0000H-03FFH)
						pdata(外部RAM，间接寻址256字节，0000H-03FFH)						
				7.MDU指令-> #pragma mdu_r515 (需要使用乘除法)						
				8.RAM绝对地址定义 uint8_t data 变量 _at_ 0x0020;
				9.观察窗口:	C:0x00	-	IROM
										D:0x00	-	IRAM
										X:0x00	- XRAM
				10.加密保护后就不能通过观察窗口查看ROM中数据，只有NOP，调试时关闭加密选项(Program Memory Serurity)=Disable	
				11.C51对于RAM指针优化较好，对于ROM指针优化不好(尽量不使用)	
				12.进入中断，常规中断会自动清除中断标志				
*故障说明
				1.WARNING L16:提示子函数没有调用
				2.注意idataRom与xdataRom默认不清零，C51只默认清除0x00-0x80Rom 
				3.AD通道打开时(ADM=0x80)，输出优先级低于AD，设置输出没有效果，需要关闭AD(ADM=0x00)才能输出
				4.PWM先设置后开启使能
*/

/***********************************************************************************************************************************************	
描述:定义格式化
描述:定义常规变量
		 8bit  = uint8  / int8  or uint8_t  / int8_t
		 16bit = uint16 / int16 or uint16_t / int16_t
		 32bit = uint32 / int32 or uint32_t / int32_t
 
描述:定义结构体变量
 		8bit  = bit8 
		16bit = bit16 
		32bit = bit32 
注意: 	8bit  = data.Byte=0xAA;
				data.B0=1;
		16bit = data.Word=0x1234;
				data.WH=0x12;		data.WL=0x34;
				data.WB0=1;			data.WB15=0;
		32bit = data.Word=0x12345678;
				data.LH=0x1234;		data.LL=0x5678;
				data.LW3=0x12;		data.LW2=0x34;	data.LW1=0x56;	data.LW0=0x78;
				data.LB0=0;			data.LB15=0;
描述:定义联合体变量
		8bit =  uain8
				data.value=0x33; 	data.p=4
		16bit = uain16
				data.value=0x33; 	data.p=4
描述：定义常量命令
		uconst = __ROM
*/
#ifndef uint8_t
#define uint8_t unsigned char
#endif  
#ifndef uint16_t
#define uint16_t unsigned int
#endif 
#ifndef uint32_t
#define uint32_t unsigned long
#endif 
#ifndef int8_t
#define int8_t signed char
#endif 
#ifndef int16_t
#define int16_t signed int
#endif 
#ifndef int32_t
#define int32_t signed long
#endif 

#ifndef uint8
#define uint8 unsigned char
#endif  
#ifndef uint16
#define uint16 unsigned int
#endif 
#ifndef uint32
#define uint32 unsigned long
#endif 
#ifndef int8
#define int8 signed char
#endif 
#ifndef int16
#define int16 signed int
#endif 
#ifndef int32
#define int32 signed long
#endif 

typedef struct bitOp
	{	uint8_t bit0:1;
		uint8_t bit1:1;
		uint8_t bit2:1;
		uint8_t bit3:1;
		uint8_t bit4:1;
		uint8_t bit5:1;
		uint8_t bit6:1;
		uint8_t bit7:1;
	}BIT;
typedef union bitDefine
	{	uint8_t Byte;
		BIT bitOp;
	}bit8_t;
#define B0 bitOp.bit0
#define B1 bitOp.bit1
#define B2 bitOp.bit2
#define B3 bitOp.bit3
#define B4 bitOp.bit4
#define B5 bitOp.bit5
#define B6 bitOp.bit6
#define B7 bitOp.bit7

typedef struct Byte
	{	bit8_t Byte_H;
		bit8_t Byte_L;
	}ByteDefine;

typedef union LONGTYPE
	{	uint16_t Word;
		ByteDefine Byte;
	}bit16_t;
#define WH		Byte.Byte_H.Byte
#define WL		Byte.Byte_L.Byte

#define WB0	  Byte.Byte_L.B0
#define WB1	  Byte.Byte_L.B1
#define WB2	  Byte.Byte_L.B2
#define WB3	  Byte.Byte_L.B3
#define WB4	  Byte.Byte_L.B4
#define WB5	  Byte.Byte_L.B5
#define WB6	  Byte.Byte_L.B6
#define WB7	  Byte.Byte_L.B7
#define WB8	  Byte.Byte_H.B0
#define WB9	  Byte.Byte_H.B1
#define WB10	Byte.Byte_H.B2
#define WB11	Byte.Byte_H.B3
#define WB12	Byte.Byte_H.B4
#define WB13	Byte.Byte_H.B5
#define WB14	Byte.Byte_H.B6
#define WB15	Byte.Byte_H.B7

typedef struct ByteTYPE
	{	bit16_t Byte_H;
		bit16_t Byte_L;
	}LongDefine;
typedef union WORDTYPE
	{	uint32_t Word;
		LongDefine Byte;
	}bit32_t;

#define LH16	Byte.Byte_H.Word
#define LL16	Byte.Byte_L.Word
#define LW3		Byte.Byte_H.WH
#define LW2		Byte.Byte_H.WL
#define LW1		Byte.Byte_L.WH
#define LW0		Byte.Byte_L.WL
#define LB0		Byte.Byte_L.Byte.Byte_L.B0
#define LB1		Byte.Byte_L.Byte.Byte_L.B1
#define LB2		Byte.Byte_L.Byte.Byte_L.B2
#define LB3		Byte.Byte_L.Byte.Byte_L.B3
#define LB4		Byte.Byte_L.Byte.Byte_L.B4
#define LB5		Byte.Byte_L.Byte.Byte_L.B5
#define LB6		Byte.Byte_L.Byte.Byte_L.B6
#define LB7		Byte.Byte_L.Byte.Byte_L.B7
#define LB8		Byte.Byte_L.Byte.Byte_H.B0
#define LB9		Byte.Byte_L.Byte.Byte_H.B1
#define LB10	Byte.Byte_L.Byte.Byte_H.B2
#define LB11	Byte.Byte_L.Byte.Byte_H.B3
#define LB12	Byte.Byte_L.Byte.Byte_H.B4
#define LB13	Byte.Byte_L.Byte.Byte_H.B5
#define LB14	Byte.Byte_L.Byte.Byte_H.B6
#define LB15	Byte.Byte_L.Byte.Byte_H.B7
#define LB16	Byte.Byte_H.Byte.Byte_L.B0
#define LB17	Byte.Byte_H.Byte.Byte_L.B1
#define LB18	Byte.Byte_H.Byte.Byte_L.B2
#define LB19	Byte.Byte_H.Byte.Byte_L.B3
#define LB20	Byte.Byte_H.Byte.Byte_L.B4
#define LB21	Byte.Byte_H.Byte.Byte_L.B5
#define LB22	Byte.Byte_H.Byte.Byte_L.B6
#define LB23	Byte.Byte_H.Byte.Byte_L.B7
#define LB24	Byte.Byte_H.Byte.Byte_H.B0
#define LB25	Byte.Byte_H.Byte.Byte_H.B1
#define LB26	Byte.Byte_H.Byte.Byte_H.B2
#define LB27	Byte.Byte_H.Byte.Byte_H.B3
#define LB28	Byte.Byte_H.Byte.Byte_H.B4
#define LB29	Byte.Byte_H.Byte.Byte_H.B5
#define LB30	Byte.Byte_H.Byte.Byte_H.B6
#define LB31	Byte.Byte_H.Byte.Byte_H.B7

typedef struct u8var {uint8_t value; uint8_t p;}uain8_t;
typedef struct u16var{uint16_t value;uint8_t p;}uain16_t;

#ifndef bit8
#define bit8 bit8_t
#endif 
#ifndef bit16
#define bit16 bit16_t
#endif 
#ifndef bit32
#define bit32 bit32_t
#endif 
#ifndef uain8
#define uain8 uain8_t
#endif 
#ifndef uain16
#define uain16 uain16_t
#endif 

#define uconst code
	
/******************************
描述:定义Keil编译器的汇编
		- NOP(x);   x为空操作的个数	
		- WDTC();	清除看门狗
		- GetADC(x) x为ADC转换的12bit数据
	  - x=Get16Table(table,p)，x=表格"table"的第"p"个数据(16bit)  
			注意：针对16位表格计算
*/

#define NOP(x) \
if(x==1){_nop_();}\
if(x==2){_nop_();_nop_();}\
if(x==3){_nop_();_nop_();_nop_();}\
if(x==4){_nop_();_nop_();_nop_();_nop_();}\
if(x==5){_nop_();_nop_();_nop_();_nop_();_nop_();}\
if(x==6){_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();}\
if(x==7){_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();}\
if(x==8){_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();}\
if(x==9){_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();}\
if(x==10){_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();}

#define	 wdtc_ 	 WDTR=0x5A;
#define	 wdtc()  WDTR=0x5A;
#define  sleep() PCON |= 0x02;
#define  sleep_  PCON |= 0x02;

#define GetAdc(x){x=0;x|=(ADB<<4);x|=(ADR&0x0F);}


/******************************
描述:位操作
	-	SETB1(data,4) :data中标志位4置1
	-	SETB0(data,4) :data中标志位4置0
		if(GETB(a,2)){}	==	if(a&0x04) {}  == if(a.2==1){}	//判断是否置1
		if(!GETB(a,2)){}								//判断是否置0
*/
#define SETB(a,b,c)	\ 
if(c==0)	{a&=~(1<<b);} \
if(c==1)	{a|= 1<<b;}
#define GETB(a,b) (a&(1<<b)) 
#define SETB0(a,b) a&=~(1<<b)	
#define SETB1(a,b) a|=(1<<b)

/******************************
描述: 伪二进制宏操作
参数: Bx(N)中N为8位二进制数,
注意:  
				- 变量 = B8(11000000);                            //相当于  a = 0xC0;
				- 变量 = B16(11000000,11000000);                  //相当于  b = 0xC0C0;
				- 变量 = B32(11000000,11000000,11000000,11000000);//相当于  c = 0xC0C0C0C0;
*/
#define  HEX__(n)   0x##n##UL
#define  B8__(x)   ( (x & 0x0000000FUL) ? 1:0 )\
    +( (x & 0x000000F0UL) ? 2:0 )\
    +( (x & 0x00000F00UL) ? 4:0 )\
    +( (x & 0x0000F000UL) ? 8:0 )\
    +( (x & 0x000F0000UL) ? 16:0 )\
    +( (x & 0x00F00000UL) ? 32:0 )\
    +( (x & 0x0F000000UL) ? 64:0 )\
    +( (x & 0xF0000000UL) ? 128:0 )
#define  B8(x)                      ((uint8_t)B8__(HEX__(x)))
#define  B16(x_msb,x_lsb)           (((uint16_t)B8(x_msb)<<8) + (uint16_t)B8(x_lsb))
#define  B32(x_msb,x_2,x_3,x_lsb)   (((uint32_t)B8(x_msb)<<24) + ((uint32_t)B8(x_2)<<16) + ((uint32_t)B8(x_3)<<8) + (uint32_t)B8(x_lsb))

/******************************
描述：SN8F57xx位地址定义
注意：直接位操作
*/
#define FP00	P00
#define FP01	P01
#define FP02	P02
#define FP03	P03
#define FP04	P04
#define FP05	P05
#define FP06	P06
#define FP07	P07

#define FP10	P10
#define FP11	P11
#define FP12	P12
#define FP13	P13
#define FP14	P14
#define FP15	P15
#define FP16	P16
#define FP17	P17

#define FP20	P20
#define FP21	P21
#define FP22	P22
#define FP23	P23
#define FP24	P24
#define FP25	P25
#define FP26	P26
#define FP27	P27

#define FP30	P30
#define FP31	P31
#define FP32	P32
#define FP33	P33
#define FP34	P34
#define FP35	P35
#define FP36	P36
#define FP37	P37

#define FP40	P40
#define FP41	P41
#define FP42	P42
#define FP43	P43
#define FP44	P44
#define FP45	P45
#define FP46	P46
#define FP47	P47

#define FP50	P50
#define FP51	P51
#define FP52	P52
#define FP53	P53
#define FP54	P54
#define FP55	P55
#define FP56	P56
#define FP57	P57

#define FC		CY
#define FGIE	EAL
#define FT0ENB 	TR0
#define FT0IEN 	ET0
#define FT0IRQ 	TF0

#define FT1ENB 	TR1
#define FT1IEN 	ET1
#define FT1IRQ 	TF1

#define FT2ENB 	TR2
#define FT2IEN 	ET2
#define FT2IRQ 	TF2
/******************************
描述：SN8F57xx位地址定义
注意：间接位操作
*/
//FLAG
#define LVD24	2
#define LVD33	1
//ADM
#define ADENB	7
#define ADS		6
#define EOC		5
//ADR
#define TCHEN	7
#define GCHS	6
//PW1M
#define PW1EN	7
#define PWNV2	3
#define PWNV1	2
#define PW1PO	0
//PW1CH
#define PWCH21 5	
#define PWCH20 4	
#define PWCH11 1	
#define PWCH10 0	
//*********************************************************************************************************************************************	
extern xdata unsigned char WorkMode;
extern xdata unsigned char FANMode;				//风速档
extern xdata unsigned char EEPROM_Minutes;
extern xdata unsigned char EEPROM_Hours;
extern xdata unsigned char EEPROM_Days;

//*********************************************************************************************************************************************	
extern bit F_POWERON;
extern bit F_LifeOver;
extern bit F_FirstPOWER;

//*********************************************************************************************************************************************	
void InitialMCU(void);
void InitialData();
void Delay1ms(unsigned int a);

#endif /* 01_Initial_H_ */
