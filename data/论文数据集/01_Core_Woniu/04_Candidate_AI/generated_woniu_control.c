#include "generated_woniu_control.h"

#include <string.h>

#include "drv_gpio.h"
#include "api_hlpress_sw.h"
#include "api_mix_io.h"
#include "api_pwmbuzz_drv.h"
#include "api_adctds.h"
#include "api_led.h"
#include "app_error_deal.h"
#include "app_filter_deal.h"
#include "app_key_deal.h"
#include "app_work_statues.h"
#include "api_canane_wifi_protocol.h"

#define WONIU_TIME_POWER_ON_SELFTEST_S      3u
#define WONIU_TIME_POWER_ON_FLUSH_S         30u
#define WONIU_TIME_MANUAL_FLUSH_S           18u
#define WONIU_TIME_SHORT_FLUSH_S            8u
#define WONIU_TIME_LONG_FLUSH_S             18u
#define WONIU_TIME_IDLE_FLUSH_MIN           (24u * 60u)
#define WONIU_TIME_LOW_PRESSURE_FAULT_S     10u
#define WONIU_TIME_PUMP_OVERTIME_S          (60u * 60u)
#define WONIU_TIME_IDLE_DISPLAY_100MS       600u
#define WONIU_TIME_FACTORY_STEP_100MS       2u
#define WONIU_TIME_TAP_FILTER_WARN_100MS    30u

#define WONIU_FILTER_ID_CF                  1u
#define WONIU_FILTER_ID_RO                  2u

typedef enum
{
    WONIU_STATE_SELFTEST = 0,
    WONIU_STATE_POWER_ON_FLUSH,
    WONIU_STATE_IDLE,
    WONIU_STATE_WATER,
    WONIU_STATE_FLUSH,
    WONIU_STATE_FAULT,
    WONIU_STATE_WIFI_FACTORY,
} WoniuState_t;

typedef enum
{
    WONIU_FLUSH_NONE = 0,
    WONIU_FLUSH_POWER_ON,
    WONIU_FLUSH_MANUAL,
    WONIU_FLUSH_SHORT_AFTER_WATER,
    WONIU_FLUSH_LONG_AFTER_WATER,
    WONIU_FLUSH_IDLE_24H,
} WoniuFlushReason_t;

typedef struct
{
    WoniuState_t state;
    WoniuFlushReason_t flush_reason;
    uint16_t selftest_s;
    uint16_t flush_s;
    uint16_t idle_display_100ms;
    uint16_t low_pressure_s;
    uint16_t tap_filter_warn_100ms;
    uint16_t factory_step_100ms;
    uint16_t factory_lamp_index;
    uint16_t idle_min;
    uint32_t water_s;
    uint8_t wifi_connected;
    uint8_t wifi_factory_mode;
    uint8_t last_tap_on;
    uint8_t filter_reset_select;
} WoniuControl_t;

static WoniuControl_t s_woniu;

static uint8_t is_tap_on(void)
{
    return (g_State_SW & WorkStateB0_SWHTAPHALL) ? 1u : 0u;
}

static uint8_t is_low_pressure_ok(void)
{
    return (g_State_SW & WorkStateB0_SWL) ? 1u : 0u;
}

static uint8_t is_filter_warn(void)
{
    return ((g_F1.state == C_FilterState_1) || (g_F2.state == C_FilterState_1)) ? 1u : 0u;
}

static uint8_t is_filter_expired(void)
{
    return ((g_F1.state >= C_FilterState_2) || (g_F2.state >= C_FilterState_2)) ? 1u : 0u;
}

static void pump_off(void)
{
    P_RO_BUMP_OFF;
    P_FLUSH_VALVE_OFF;
}

static void water_path_on(void)
{
    P_BREAK_VALVE_ON;
    P_FLUSH_VALVE_OFF;
    P_RO_BUMP_ON;
}

static void flush_path_on(void)
{
    P_BREAK_VALVE_ON;
    P_FLUSH_VALVE_ON;
    P_RO_BUMP_ON;
}

static void inlet_cutoff(void)
{
    P_RO_BUMP_OFF;
    P_FLUSH_VALVE_OFF;
    P_BREAK_VALVE_OFF;
}

static void all_led_off(void)
{
    g_LEDdis_1.ledbyte = 0x00u;
    g_tap_disctl = C_TAP_DISOFF;
}

static void set_all_blue(void)
{
    g_LEDdis_1.ledbyte = 0x55u;
}

static void set_all_red(void)
{
    g_LEDdis_1.ledbyte = 0xAAu;
}

static void start_flush(WoniuFlushReason_t reason, uint16_t seconds)
{
    s_woniu.flush_reason = reason;
    s_woniu.flush_s = seconds;
    s_woniu.state = WONIU_STATE_FLUSH;
    flush_path_on();
}

static void stop_flush(void)
{
    s_woniu.flush_reason = WONIU_FLUSH_NONE;
    s_woniu.flush_s = 0u;
    pump_off();
    s_woniu.state = WONIU_STATE_IDLE;
}

static void enter_fault(uint8_t error_flag)
{
    g_Error_Flag |= error_flag;
    s_woniu.state = WONIU_STATE_FAULT;
    if (error_flag == cf_Error3)
    {
        inlet_cutoff();
        BuzzConfig_fun(5u, 5u, 255u);
    }
    else
    {
        pump_off();
    }
}

static void clear_recoverable_faults(void)
{
    if (is_low_pressure_ok())
    {
        g_Error_Flag &= (uint8_t)(~cf_Error8);
        s_woniu.low_pressure_s = 0u;
    }
}

static void update_filter_life_by_spec(void)
{
    switch (g_Dip_SW_sta)
    {
    case PROC_400G_OPT:
        g_F1TotalLife_H = 8760u;
        g_F2TotalLife_H = 26280u;
        g_F1TotalLife_Flow = 3300u;
        g_F2TotalLife_Flow = 8400u;
        break;
    case PROC_800G_OPT:
        g_F1TotalLife_H = 8760u;
        g_F2TotalLife_H = 26280u;
        g_F1TotalLife_Flow = 3300u;
        g_F2TotalLife_Flow = 5700u;
        break;
    case PROC_1000G_OPT:
        g_F1TotalLife_H = 8760u;
        g_F2TotalLife_H = 26280u;
        g_F1TotalLife_Flow = 3300u;
        g_F2TotalLife_Flow = 4560u;
        break;
    default:
        break;
    }
}

static void update_display_100ms(void)
{
    static uint8_t flash_500ms;
    static uint8_t wifi_flash_4s;

    flash_500ms++;
    if (flash_500ms >= 10u)
    {
        flash_500ms = 0u;
    }

    wifi_flash_4s++;
    if (wifi_flash_4s >= 40u)
    {
        wifi_flash_4s = 0u;
    }

    all_led_off();

    if ((s_woniu.state == WONIU_STATE_SELFTEST) && (s_woniu.selftest_s >= 2u))
    {
        set_all_blue();
    }
    else if ((s_woniu.state == WONIU_STATE_SELFTEST) && (s_woniu.selftest_s >= 1u))
    {
        set_all_red();
    }
    else if (s_woniu.state == WONIU_STATE_SELFTEST)
    {
        set_all_blue();
    }
    else if (s_woniu.state == WONIU_STATE_WIFI_FACTORY)
    {
        if (s_woniu.factory_lamp_index == 0u)
        {
            g_LEDdis_1.ledbits.b_Led_watb = 1u;
        }
        else if (s_woniu.factory_lamp_index == 1u)
        {
            g_LEDdis_1.ledbits.b_Led_cfb = 1u;
        }
        else if (s_woniu.factory_lamp_index == 2u)
        {
            g_LEDdis_1.ledbits.b_Led_rob = 1u;
        }
        else
        {
            g_LEDdis_1.ledbits.b_led_errb = 1u;
        }
    }
    else if (g_Error_Flag & cf_Error3)
    {
        g_LEDdis_1.ledbits.b_Led_watr = 1u;
        if (flash_500ms >= 5u)
        {
            g_tap_disctl = C_TAP_DISORG;
        }
    }
    else if (g_Error_Flag & cf_Error1)
    {
        if (flash_500ms >= 5u)
        {
            g_LEDdis_1.ledbits.b_Led_watr = 1u;
            g_tap_disctl = C_TAP_DISORG;
        }
        g_LEDdis_1.ledbits.b_Led_cfb = 1u;
        g_LEDdis_1.ledbits.b_Led_rob = 1u;
    }
    else if (g_Error_Flag & cf_Error8)
    {
        if (flash_500ms >= 5u)
        {
            g_LEDdis_1.ledbits.b_Led_watb = 1u;
            g_LEDdis_1.ledbits.b_Led_cfb = 1u;
            g_LEDdis_1.ledbits.b_Led_rob = 1u;
        }
    }
    else if ((s_woniu.state == WONIU_STATE_FLUSH) ||
             (s_woniu.state == WONIU_STATE_POWER_ON_FLUSH))
    {
        g_LEDdis_1.ledbits.b_Led_watb = 1u;
        if (flash_500ms >= 5u)
        {
            g_LEDdis_1.ledbits.b_Led_cfb = 1u;
            g_LEDdis_1.ledbits.b_Led_rob = 1u;
        }
    }
    else if (s_woniu.state == WONIU_STATE_WATER)
    {
        if (flash_500ms >= 5u)
        {
            g_LEDdis_1.ledbits.b_Led_watb = 1u;
        }
    }
    else if (s_woniu.idle_display_100ms > 0u)
    {
        g_LEDdis_1.ledbits.b_Led_watb = 1u;
    }

    if (g_F1.state >= C_FilterState_2)
    {
        g_LEDdis_1.ledbits.b_Led_cfr = 1u;
    }
    else if ((g_F1.state == C_FilterState_1) && (flash_500ms >= 5u))
    {
        g_LEDdis_1.ledbits.b_Led_cfb = 1u;
    }
    else if (g_F1.state == C_FilterState_0)
    {
        g_LEDdis_1.ledbits.b_Led_cfb = 1u;
    }

    if (g_F2.state >= C_FilterState_2)
    {
        g_LEDdis_1.ledbits.b_Led_ror = 1u;
    }
    else if ((g_F2.state == C_FilterState_1) && (flash_500ms >= 5u))
    {
        g_LEDdis_1.ledbits.b_Led_rob = 1u;
    }
    else if (g_F2.state == C_FilterState_0)
    {
        g_LEDdis_1.ledbits.b_Led_rob = 1u;
    }

    if (s_woniu.wifi_connected)
    {
        g_LEDdis_1.ledbits.b_led_errb = 1u;
    }
    else if (wifi_flash_4s >= 35u)
    {
        g_LEDdis_1.ledbits.b_led_errb = 1u;
    }

    if (is_tap_on())
    {
        if (is_filter_expired())
        {
            g_tap_disctl = C_TAP_DISORG;
        }
        else if (is_filter_warn())
        {
            if (s_woniu.tap_filter_warn_100ms < WONIU_TIME_TAP_FILTER_WARN_100MS)
            {
                if (flash_500ms >= 5u)
                {
                    g_tap_disctl = C_TAP_DISORG;
                }
            }
            else
            {
                g_tap_disctl = C_TAP_DISBLUE;
            }
        }
        else
        {
            g_tap_disctl = C_TAP_DISBLUE;
        }
    }
}

void WoniuControl_Init(void)
{
    memset(&s_woniu, 0, sizeof(s_woniu));
    s_woniu.state = WONIU_STATE_SELFTEST;
    s_woniu.selftest_s = WONIU_TIME_POWER_ON_SELFTEST_S;
    s_woniu.idle_display_100ms = WONIU_TIME_IDLE_DISPLAY_100MS;
    s_woniu.filter_reset_select = WONIU_FILTER_ID_CF;
    update_filter_life_by_spec();
    P_BREAK_VALVE_ON;
    pump_off();
    BuzzConfig_fun(30u, 1u, 1u);
}

void WoniuControl_10ms(void)
{
    uint8_t tap_on = is_tap_on();

    update_filter_life_by_spec();
    clear_recoverable_faults();

    if (g_Error_Flag & (cf_Error1 | cf_Error3 | cf_Error8))
    {
        if (g_Error_Flag & cf_Error3)
        {
            inlet_cutoff();
        }
        s_woniu.state = WONIU_STATE_FAULT;
    }

    if (s_woniu.state == WONIU_STATE_SELFTEST)
    {
        pump_off();
        return;
    }

    if (s_woniu.state == WONIU_STATE_FAULT)
    {
        if ((g_Error_Flag & (cf_Error1 | cf_Error3 | cf_Error8)) == 0u)
        {
            s_woniu.state = WONIU_STATE_IDLE;
        }
        return;
    }

    if ((s_woniu.state == WONIU_STATE_FLUSH) && tap_on)
    {
        s_woniu.flush_s = 0u;
        s_woniu.flush_reason = WONIU_FLUSH_NONE;
        s_woniu.state = WONIU_STATE_WATER;
    }

    if (tap_on)
    {
        s_woniu.idle_min = 0u;
        s_woniu.idle_display_100ms = WONIU_TIME_IDLE_DISPLAY_100MS;
        water_path_on();
        s_woniu.state = WONIU_STATE_WATER;
    }
    else if (s_woniu.state == WONIU_STATE_WATER)
    {
        pump_off();
        if (s_woniu.water_s >= (30u * 60u))
        {
            start_flush(WONIU_FLUSH_LONG_AFTER_WATER, WONIU_TIME_LONG_FLUSH_S);
        }
        else if (s_woniu.water_s > 0u)
        {
            start_flush(WONIU_FLUSH_SHORT_AFTER_WATER, WONIU_TIME_SHORT_FLUSH_S);
        }
        else
        {
            s_woniu.state = WONIU_STATE_IDLE;
        }
        s_woniu.water_s = 0u;
    }
    else if (s_woniu.state == WONIU_STATE_FLUSH)
    {
        flush_path_on();
    }
    else if (s_woniu.state == WONIU_STATE_WIFI_FACTORY)
    {
        if (tap_on)
        {
            water_path_on();
        }
        else
        {
            pump_off();
        }
    }
    else
    {
        pump_off();
        s_woniu.state = WONIU_STATE_IDLE;
    }

    s_woniu.last_tap_on = tap_on;
}

void WoniuControl_100ms(void)
{
    if (s_woniu.idle_display_100ms > 0u)
    {
        s_woniu.idle_display_100ms--;
    }

    if (is_tap_on() && (s_woniu.tap_filter_warn_100ms < WONIU_TIME_TAP_FILTER_WARN_100MS))
    {
        s_woniu.tap_filter_warn_100ms++;
    }
    else if (!is_tap_on())
    {
        s_woniu.tap_filter_warn_100ms = 0u;
    }

    if (s_woniu.state == WONIU_STATE_WIFI_FACTORY)
    {
        s_woniu.factory_step_100ms++;
        if (s_woniu.factory_step_100ms >= WONIU_TIME_FACTORY_STEP_100MS)
        {
            s_woniu.factory_step_100ms = 0u;
            s_woniu.factory_lamp_index++;
            if (s_woniu.factory_lamp_index >= 4u)
            {
                s_woniu.factory_lamp_index = 0u;
            }
        }
    }

    update_display_100ms();
    LED_Drv_Out_fun();
    TAP_Dis_drv_fun();
}

void WoniuControl_1s(void)
{
    if (s_woniu.selftest_s > 0u)
    {
        s_woniu.selftest_s--;
        if (s_woniu.selftest_s == 0u)
        {
            start_flush(WONIU_FLUSH_POWER_ON, WONIU_TIME_POWER_ON_FLUSH_S);
        }
        return;
    }

    if (s_woniu.state == WONIU_STATE_FLUSH)
    {
        if (s_woniu.flush_s > 0u)
        {
            s_woniu.flush_s--;
        }
        if (s_woniu.flush_s == 0u)
        {
            stop_flush();
        }
    }

    if (s_woniu.state == WONIU_STATE_WATER)
    {
        s_woniu.water_s++;
        if (!is_low_pressure_ok())
        {
            if (s_woniu.low_pressure_s < WONIU_TIME_LOW_PRESSURE_FAULT_S)
            {
                s_woniu.low_pressure_s++;
            }
            if (s_woniu.low_pressure_s >= WONIU_TIME_LOW_PRESSURE_FAULT_S)
            {
                enter_fault(cf_Error8);
            }
        }
        else
        {
            s_woniu.low_pressure_s = 0u;
        }

        if (s_woniu.water_s >= WONIU_TIME_PUMP_OVERTIME_S)
        {
            enter_fault(cf_Error1);
            BuzzConfig_fun(5u, 5u, 10u);
        }
    }

    if ((s_woniu.state == WONIU_STATE_IDLE) && !is_tap_on())
    {
        static uint8_t idle_60s;
        idle_60s++;
        if (idle_60s >= 60u)
        {
            idle_60s = 0u;
            if (s_woniu.idle_min < WONIU_TIME_IDLE_FLUSH_MIN)
            {
                s_woniu.idle_min++;
            }
            if (s_woniu.idle_min >= WONIU_TIME_IDLE_FLUSH_MIN)
            {
                s_woniu.idle_min = 0u;
                start_flush(WONIU_FLUSH_IDLE_24H, WONIU_TIME_MANUAL_FLUSH_S);
            }
        }
    }

    if (g_F1.state >= C_FilterState_2)
    {
        g_Error_Flag |= cf_Error4;
    }
    if (g_F2.state >= C_FilterState_2)
    {
        g_Error_Flag |= cf_Error4;
    }
}

void WoniuControl_OnKey(WoniuKeyEvent_t event)
{
    s_woniu.idle_display_100ms = WONIU_TIME_IDLE_DISPLAY_100MS;

    switch (event)
    {
    case WONIU_KEY_SELECT_SHORT:
        if (s_woniu.filter_reset_select == WONIU_FILTER_ID_CF)
        {
            s_woniu.filter_reset_select = WONIU_FILTER_ID_RO;
        }
        else
        {
            s_woniu.filter_reset_select = WONIU_FILTER_ID_CF;
        }
        BuzzConfig_fun(1u, 1u, 1u);
        break;
    case WONIU_KEY_RESET_LONG_3S:
        if (s_woniu.filter_reset_select == WONIU_FILTER_ID_CF)
        {
            g_RstFilter_cmd |= C_RST_CF_FILTER;
        }
        else
        {
            g_RstFilter_cmd |= C_RST_RO_FILTER;
        }
        BuzzConfig_fun(1u, 1u, 2u);
        break;
    case WONIU_KEY_SELECT_RESET_LONG_3S:
        if (s_woniu.state == WONIU_STATE_FLUSH)
        {
            stop_flush();
        }
        else
        {
            start_flush(WONIU_FLUSH_MANUAL, WONIU_TIME_MANUAL_FLUSH_S);
        }
        BuzzConfig_fun(1u, 1u, 1u);
        break;
    case WONIU_KEY_SELECT_LONG_8S:
        g_wifi_usr_extfalg.bits.b_wf_reset = 1u;
        s_woniu.wifi_connected = 0u;
        BuzzConfig_fun(1u, 1u, 1u);
        break;
    case WONIU_KEY_FACTORY_SEQUENCE:
        s_woniu.wifi_factory_mode = 1u;
        g_wifi_usr_extfalg.bits.b_wf_infactorymode = 1u;
        s_woniu.state = WONIU_STATE_WIFI_FACTORY;
        s_woniu.factory_lamp_index = 0u;
        BuzzConfig_fun(10u, 1u, 3u);
        break;
    default:
        break;
    }
}

void WoniuControl_OnWifiConnected(uint8_t connected)
{
    s_woniu.wifi_connected = connected ? 1u : 0u;
    g_wifi_usr_falg.bits.b_wfcnn_ok = s_woniu.wifi_connected;
}

void WoniuControl_OnAppFilterReset(uint8_t filter_id)
{
    if (filter_id == WONIU_FILTER_ID_CF)
    {
        g_RstFilter_cmd |= C_RST_CF_FILTER;
    }
    else if (filter_id == WONIU_FILTER_ID_RO)
    {
        g_RstFilter_cmd |= C_RST_RO_FILTER;
    }
    BuzzConfig_fun(1u, 1u, 2u);
}

void WoniuControl_OnWifiFactoryDone(uint8_t ok)
{
    s_woniu.wifi_factory_mode = 0u;
    g_wifi_usr_extfalg.bits.b_wf_infactorymode = 0u;
    if (ok)
    {
        s_woniu.state = WONIU_STATE_IDLE;
    }
    else
    {
        s_woniu.state = WONIU_STATE_IDLE;
    }
}

uint8_t WoniuControl_GetFaultCode(void)
{
    if (g_Error_Flag & cf_Error3)
    {
        return 1u;
    }
    if (g_Error_Flag & cf_Error1)
    {
        return 2u;
    }
    if (g_F1.state >= C_FilterState_2)
    {
        return 3u;
    }
    if (g_F2.state >= C_FilterState_2)
    {
        return 4u;
    }
    if (g_Error_Flag & cf_Error8)
    {
        return 5u;
    }
    return 0u;
}

uint8_t WoniuControl_GetWorkState(void)
{
    return (uint8_t)s_woniu.state;
}

uint8_t WoniuControl_GetFactoryMode(void)
{
    return s_woniu.wifi_factory_mode;
}
