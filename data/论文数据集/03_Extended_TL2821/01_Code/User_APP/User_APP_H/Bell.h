// ********************************************************************************
// File   :  05_Bell.h
// Author :  Chen Jia Sheng
//        :  Xiamen Chipsun
// ********************************************************************************
#ifndef Bell_H_
#define Bell_H_

//********************************************************************************

//====================================================================================//
#define		Beautiful_Short_Time		20												//单美音的尾音时间：80*10ms=800ms	
#define		Beautiful_Long_Time			80

// ********************************************************************************
//蜂鸣器响3声(每声响0.2S，停0.8S)后1长停2S;可以根据需要变更
#define 	BeepONTime							20						
#define 	BeepCycleTime						20+80						//每声的周期
#define 	BeepCycleON							3								//1循环内响的次数
//********************************************************************************



//********************************************************************************
extern xdata unsigned char  BeepType;							//1 为 1-2-3升调美音；2 为  3-2-1降调美音；3 为   短美音	
extern xdata unsigned char  Beep_Count;						//美音计时
extern xdata unsigned char  Beep_Count1;					//美音计时

extern bit F_RiseTune;									//1-2-3升调美音
extern bit F_DownTune;									//3-2-1降调美音
extern bit F_Beautiful_1short;					//短美音
extern bit F_Beautiful_1long;						//长美音
extern bit F_MU;
extern bit F_Beautiful_3short;

//********************************************************************************
void Beautiful_Buzzer_MAINLOOP();
void BuzCall(unsigned char BeepTime1,unsigned int BeepCallTimeTemp2,unsigned int BeepStopTimeTemp2);



#endif /* 05_Bell_H_ */