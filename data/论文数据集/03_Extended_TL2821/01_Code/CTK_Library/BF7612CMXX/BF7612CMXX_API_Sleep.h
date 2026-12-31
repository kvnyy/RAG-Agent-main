#ifndef __BF7612CMXX_API_SLEEP_H__
#define __BF7612CMXX_API_SLEEP_H__

#define SLEEP_MODE   		0//设置Sleep模式：0关闭；1开启。

#if SLEEP_MODE
	extern bit Sleep_Flag;
	extern uint xdata Sleep_Count;
	extern void Sleep(void);
#endif

#endif