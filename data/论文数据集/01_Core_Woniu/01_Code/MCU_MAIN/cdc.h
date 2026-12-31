/* Includes ------------------------------------------------------------------*/
#ifndef __CDC_H
#define __CDC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "bf7807amxx_hal.h"
#include "bf7807amxx_init.h"
#include "gpio.h"

extern CDC_HandleTypeDef cdc_init;

void User_CDC_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* __CDC_H */
