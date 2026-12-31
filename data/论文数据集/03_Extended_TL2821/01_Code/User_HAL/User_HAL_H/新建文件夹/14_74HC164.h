#ifndef _22_74HC164_h_
#define _22_74HC164_h_
//*********************************************************************************************************************************************	
#if _74HC164_EN

//*********************************************************************************************************************************************	
#define	IO_HC164_CLK						P72
#define HC164_CLKMON()					SETB1(P7M,2);							//0输入  1输出
#define HC164_CLKUR()						SETB0(P7UR,2);						//1上拉  0禁止
#define HC164_CLK_HI()					IO_HC164_CLK = 1	
#define HC164_CLK_LOW()					IO_HC164_CLK = 0	


#define	IO_HC164_DA							P73
#define HC164_DAMON()						SETB1(P7M,3);							//0输入  1输出
#define HC164_DAUR()						SETB0(P7UR,3);						//1上拉  0禁止
#define HC164_DA_HI()						IO_HC164_DA = 1	
#define HC164_DA_LOW()					IO_HC164_DA = 0	


#define	IO_Green1								P22
#define Green1MON()							SETB1(P2M,2);							//0输入  1输出
#define Green1UR()							SETB0(P2UR,2);						//1上拉  0禁止
#define Green1_ON()							IO_Green1 = 1
#define Green1_OFF()						IO_Green1 = 0

#define	IO_Blue1								P23
#define Blue1MON()							SETB1(P2M,3);							//0输入  1输出
#define Blue1UR()								SETB0(P2UR,3);						//1上拉  0禁止
#define Blue1_ON()							IO_Blue1 = 1
#define Blue1_OFF()							IO_Blue1 = 0

#define	IO_Red1									P21
#define Red1MON()								SETB1(P2M,1);							//0输入  1输出
#define Red1UR()								SETB0(P2UR,1);						//1上拉  0禁止
#define Red1_ON()								IO_Red1 = 1
#define Red1_OFF()							IO_Red1 = 0

#define	IO_Green2								P62
#define Green2MON()							SETB1(P6M,2);							//0输入  1输出
#define Green2UR()							SETB0(P6UR,2);						//1上拉  0禁止
#define Green2_ON()							IO_Green2 = 1
#define Green2_OFF()						IO_Green2 = 0

#define	IO_Blue2								P61
#define Blue2MON()							SETB1(P6M,1);							//0输入  1输出
#define Blue2UR()								SETB0(P6UR,1);						//1上拉  0禁止
#define Blue2_ON()							IO_Blue2 = 1
#define Blue2_OFF()							IO_Blue2 = 0

#define	IO_Red2									P24
#define Red2MON()								SETB1(P2M,4);							//0输入  1输出
#define Red2UR()								SETB0(P2UR,4);						//1上拉  0禁止
#define Red2_ON()								IO_Red2 = 1
#define Red2_OFF()							IO_Red2 = 0

#define	IO_Green3								P01
#define Green3MON()							SETB1(P0M,1);							//0输入  1输出
#define Green3UR()							SETB0(P0UR,1);						//1上拉  0禁止
#define Green3_ON()							IO_Green3 = 1
#define Green3_OFF()						IO_Green3 = 0

#define	IO_Blue3								P00
#define Blue3MON()							SETB1(P0M,0);							//0输入  1输出
#define Blue3UR()								SETB0(P0UR,0);						//1上拉  0禁止
#define Blue3_ON()							IO_Blue3 = 1
#define Blue3_OFF()							IO_Blue3 = 0

#define	IO_Red3									P13
#define Red3MON()								SETB1(P1M,3);							//0输入  1输出
#define Red3UR()								SETB0(P1UR,3);						//1上拉  0禁止
#define Red3_ON()								IO_Red3 = 1
#define Red3_OFF()							IO_Red3 = 0

//*********************************************************************************************************************************************	



//*********************************************************************************************************************************************	
void Initial_74HC164();
void Send164Data();
void Send164_1Byte( );

#endif

#endif
