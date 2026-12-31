/**
 * @file led_blink_module.c
 * @brief 非阻塞LED闪烁控制模块（基于50ms时基）
 * @author Qwen
 * @date 2025-12-22
 *
 * 特性：
 * - 支持配置亮时间、灭时间、闪烁次数
 * - 使用50ms系统时基，非阻塞实现
 * - 基于有限状态机（FSM）控制逻辑
 * - 用户需提供 LED_On() / LED_Off() 硬件抽象函数
 */

#include <stdint.h>
#include <stdbool.h>

// 用户需在其他文件中实现这两个函数
extern void LED_On(void);
extern void LED_Off(void);

// 模块内部状态枚举
typedef enum {
    STATE_IDLE,         ///< 空闲状态：LED关闭，无闪烁任务
    STATE_ON,           ///< LED点亮中
    STATE_OFF,          ///< LED熄灭中（闪烁间隔）
} BlinkState_t;

// 模块内部变量（静态，仅本文件可见）
static BlinkState_t s_state = STATE_IDLE;        ///< 当前状态
static uint16_t s_on_ticks = 0;                  ///< 亮时间（单位：50ms tick）
static uint16_t s_off_ticks = 0;                 ///< 灭时间（单位：50ms tick）
static uint16_t s_total_count = 0;               ///< 总闪烁次数（每次亮算一次）
static uint16_t s_current_count = 0;             ///< 已完成的闪烁次数
static uint16_t s_timer = 0;                     ///< 状态持续计时器（单位：50ms tick）

/**
 * @brief 配置LED闪烁参数
 *
 * @param on_ms   LED点亮持续时间（毫秒），必须是50的倍数（如100, 250等）
 * @param off_ms  LED熄灭持续时间（毫秒），必须是50的倍数
 * @param count   闪烁次数（0表示无限循环，>0表示有限次数）
 *
 * @note 调用此函数会立即停止当前闪烁并应用新配置
 */
void Module_Config(uint16_t on_ms, uint16_t off_ms, uint16_t count)
{
    // 将毫秒转换为50ms tick数（向上取整处理，但要求输入为50倍数）
    s_on_ticks = on_ms / 50;
    s_off_ticks = off_ms / 50;
    s_total_count = count;
    s_current_count = 0;

    // 立即进入空闲状态，下次主循环将根据配置启动
    s_state = STATE_IDLE;
    s_timer = 0;

    // 确保LED初始为关闭状态
    LED_Off();
}

/**
 * @brief LED闪烁模块主循环函数
 *
 * @note 必须由系统每50ms调用一次（例如放在SysTick中断回调或主循环定时器中）
 *       此函数执行时间极短，不会阻塞系统
 */
void Module_Mainloop(void)
{
    // 空闲状态：等待有效配置后启动
    if (s_state == STATE_IDLE)
    {
        // 如果配置了闪烁次数（count > 0）或无限闪烁（count == 0），则启动
        if (s_total_count > 0 || s_total_count == 0)
        {
            // 启动第一次闪烁
            s_state = STATE_ON;
            s_timer = 0;
            s_current_count = 0;
            LED_On(); // 点亮LED
        }
        return;
    }

    // 状态计时器递增（每个调用代表过去50ms）
    s_timer++;

    // 根据当前状态处理
    switch (s_state)
    {
        case STATE_ON:
            // 检查亮时间是否到期
            if (s_timer >= s_on_ticks)
            {
                LED_Off(); // 熄灭LED

                // 如果闪烁次数有限且已完成全部次数，则进入空闲
                if (s_total_count > 0 && (s_current_count + 1) >= s_total_count)
                {
                    s_state = STATE_IDLE;
                }
                else
                {
                    // 进入灭状态，准备下一次闪烁
                    s_state = STATE_OFF;
                    s_current_count++; // 完成一次“亮”计为一次闪烁
                }
                s_timer = 0; // 重置计时器
            }
            break;

        case STATE_OFF:
            // 检查灭时间是否到期
            if (s_timer >= s_off_ticks)
            {
                // 如果是无限闪烁（count == 0），直接重启亮状态
                if (s_total_count == 0)
                {
                    s_state = STATE_ON;
                    LED_On();
                    s_timer = 0;
                }
                // 如果是有限闪烁，检查是否还有剩余次数
                else if (s_current_count < s_total_count)
                {
                    s_state = STATE_ON;
                    LED_On();
                    s_timer = 0;
                }
                else
                {
                    // 所有闪烁完成，回到空闲
                    s_state = STATE_IDLE;
                    s_timer = 0;
                }
            }
            break;

        default:
            // 安全处理：异常状态回到空闲
            s_state = STATE_IDLE;
            s_timer = 0;
            LED_Off();
            break;
    }
}