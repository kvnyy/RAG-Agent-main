//***************************************************************************************************************** 
//Copyright: chipsun 2020
//File name: Step_Initial.h
//Author: 
//Version: V00
//Description:步进电机IO口的初始化
//***************************************************************************************************************** 
#ifndef Step_Initial_H
#define Step_Initial_H
//*****************************************************************************************************************
#define Step1_A 								PC7
#define Step1_B 								PD1
#define Step1_C 								PD2
#define Step1_D 								PD3

//*****************************************************************************************************************
#define Step1_A_Initial()				TRISC &= ~0x80		//0：输出；1：输入；
#define Step1_B_Initial()				TRISD &= ~0x01
#define Step1_C_Initial()				TRISD &= ~0x02
#define Step1_D_Initial()				TRISD &= ~0x04
//*****************************************************************************************************************
#define Step1_A_SetHigh()				Step1_A = 1
#define Step1_B_SetHigh()				Step1_B = 1
#define Step1_C_SetHigh()				Step1_C = 1
#define Step1_D_SetHigh()				Step1_D = 1

#define Step1_A_SetLow()				Step1_A = 0
#define Step1_B_SetLow()				Step1_B = 0
#define Step1_C_SetLow()				Step1_C = 0
#define Step1_D_SetLow()				Step1_D = 0

//*****************************************************************************************************************
void Step_Initial(void);

#endif


