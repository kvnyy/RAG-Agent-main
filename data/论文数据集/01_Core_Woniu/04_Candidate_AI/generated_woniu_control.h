#ifndef GENERATED_WONIU_CONTROL_H
#define GENERATED_WONIU_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <datatype.h>

typedef enum
{
    WONIU_KEY_NONE = 0,
    WONIU_KEY_SELECT_SHORT,
    WONIU_KEY_RESET_SHORT,
    WONIU_KEY_SELECT_RESET_LONG_3S,
    WONIU_KEY_SELECT_LONG_8S,
    WONIU_KEY_RESET_LONG_3S,
    WONIU_KEY_FACTORY_SEQUENCE,
} WoniuKeyEvent_t;

void WoniuControl_Init(void);
void WoniuControl_10ms(void);
void WoniuControl_100ms(void);
void WoniuControl_1s(void);

void WoniuControl_OnKey(WoniuKeyEvent_t event);
void WoniuControl_OnWifiConnected(uint8_t connected);
void WoniuControl_OnAppFilterReset(uint8_t filter_id);
void WoniuControl_OnWifiFactoryDone(uint8_t ok);

uint8_t WoniuControl_GetFaultCode(void);
uint8_t WoniuControl_GetWorkState(void);
uint8_t WoniuControl_GetFactoryMode(void);

#ifdef __cplusplus
}
#endif

#endif
