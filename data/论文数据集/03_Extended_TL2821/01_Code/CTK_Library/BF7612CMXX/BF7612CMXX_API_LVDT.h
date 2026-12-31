#ifndef __BF7612CMXX_API_LVDT_H__
#define __BF7612CMXX_API_LVDT_H__


#define	VolDet_EN				0	//降压检测使能配置	 				1:使能编译，0:不使能编译

#define LVDT_IE_SET IEN2 |= 0x01												//开LVDT中断使能
#define LVDT_IE_CLR IEN2 &= ~0x01												//关LVDT中断使能
#define LVDT_IP_SET IPL2  |= 0x01												//设置LVDT中断优先级为高
#define LVDT_IP_CLR IPL2 &= ~0x01												//设置LVDT中断优先级为低
#define LVDT_INT_FLAG_CLR 			IRCON2 &= ~0x01					//清除低电压检测中断标志位
#define LVDT_INT_DOWN_FLAG_CLR 	INT_POBO_STAT &= ~0x01	//清除LVDT下降中断标志位
#define LVDT_INT_UP_FLAG_CLR 		INT_POBO_STAT &= ~0x02	//清除LVDT上升中断标志位
#define LVDT_ON PD_ANA &= ~0x10					   							//开启低电压检测模块
#define LVDT_OFF PD_ANA |= 0x10				   							  //关闭低电压检测模块
#define V_LVDT_SET(x) {SEL_LVDT_VTH &= ~(0x03);SEL_LVDT_VTH |= (0x03&(x));}//设置低电压升检测点:(0-2.4V)-(1-3.0V)-(2-3.6V)-(3-4.2V)


extern bit Low_Volotage_Flag;
extern bit Low_Volotage_Flag_First;
extern uint Low_Volotage_Flag_Count;

extern void LVDT_Init(void);

#endif