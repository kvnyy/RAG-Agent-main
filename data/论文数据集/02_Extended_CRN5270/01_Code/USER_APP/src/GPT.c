/************************************************************
 * File:    led_blink_module.c
 * Author:  Generated
 * Brief:   Non-blocking LED blink control module (50ms tick)
 ************************************************************/

#include <stdint.h>

/* ================= 用户需提供的硬件接口 ================= */
void LED_On(void);
void LED_Off(void);

/* ================= 状态机定义 ================= */
typedef enum
{
    LED_STATE_IDLE = 0,
    LED_STATE_ON,
    LED_STATE_OFF
} LedState_t;

/* ================= 模块内部变量 ================= */
static LedState_t led_state = LED_STATE_IDLE;

/* 时间参数（单位：50ms） */
static uint16_t on_time_cfg  = 0;
static uint16_t off_time_cfg = 0;

/* 运行时变量 */
static uint16_t time_cnt     = 0;
static uint16_t blink_total  = 0;
static uint16_t blink_done   = 0;

/* ================= 接口函数 ================= */

/**
 * @brief LED 闪烁参数配置
 * @param on    亮时间（单位：50ms）
 * @param off   灭时间（单位：50ms）
 * @param count 闪烁次数
 */
void Module_Config(uint16_t on, uint16_t off, uint16_t count)
{
    /* 参数防御（别假设用户永远正确） */
    if ((on == 0) || (off == 0) || (count == 0))
    {
        led_state = LED_STATE_IDLE;
        LED_Off();
        return;
    }

    on_time_cfg  = on;
    off_time_cfg = off;
    blink_total  = count;

    time_cnt    = 0;
    blink_done  = 0;

    led_state = LED_STATE_ON;
    LED_On();
}

/**
 * @brief LED 模块主循环
 * @note  需每 50ms 调用一次（例如在 SysTick / 定时器中）
 */
void Module_Mainloop(void)
{
    switch (led_state)
    {
        case LED_STATE_IDLE:
            /* 空闲态，不做任何事 */
            break;

        case LED_STATE_ON:
            time_cnt++;
            if (time_cnt >= on_time_cfg)
            {
                time_cnt = 0;
                LED_Off();
                led_state = LED_STATE_OFF;
            }
            break;

        case LED_STATE_OFF:
            time_cnt++;
            if (time_cnt >= off_time_cfg)
            {
                time_cnt = 0;
                blink_done++;

                if (blink_done >= blink_total)
                {
                    led_state = LED_STATE_IDLE;
                    LED_Off();
                }
                else
                {
                    LED_On();
                    led_state = LED_STATE_ON;
                }
            }
            break;

        default:
            /* 理论上不会到这，防御性处理 */
            led_state = LED_STATE_IDLE;
            LED_Off();
            break;
    }
}
