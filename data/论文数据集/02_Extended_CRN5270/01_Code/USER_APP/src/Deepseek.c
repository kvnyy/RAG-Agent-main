/**
  * @file    led_blink.c
  * @brief   LED闪烁控制模块
  * @details 非阻塞实现，50ms时基，支持可配置参数
  * @version 1.0
  */

#include "led_blink.h"

/* 私有变量定义 -----------------------------------------------------------*/
static Blink_State_t blink_state = BLINK_STATE_IDLE;  // 当前状态
static uint32_t timer_counter = 0;                   // 50ms计时器计数
static Blink_Config_t blink_config;                  // 闪烁配置参数
static uint16_t blink_counter = 0;                   // 闪烁次数计数

/* 外部硬件控制函数声明 ---------------------------------------------------*/
extern void LED_On(void);    // 点亮LED
extern void LED_Off(void);   // 熄灭LED

/* 私有函数声明 -----------------------------------------------------------*/
static void Enter_Blink_State(Blink_State_t new_state);

/**
  * @brief  模块主循环，需要每50ms调用一次
  * @param  None
  * @retval None
  * @note   此函数必须在50ms定时中断或主循环中周期性调用
  */
void Module_Mainloop(void)
{
    switch (blink_state)
    {
        case BLINK_STATE_IDLE:
            // 空闲状态，不执行任何操作
            break;
            
        case BLINK_STATE_ON:
            timer_counter++;
            
            // LED亮时间到达，切换到灭状态
            if (timer_counter >= blink_config.on_time)
            {
                Enter_Blink_State(BLINK_STATE_OFF);
            }
            break;
            
        case BLINK_STATE_OFF:
            timer_counter++;
            
            // LED灭时间到达
            if (timer_counter >= blink_config.off_time)
            {
                // 如果设置了闪烁次数限制
                if (blink_config.blink_count > 0)
                {
                    blink_counter++;
                    
                    // 达到指定闪烁次数，返回空闲状态
                    if (blink_counter >= blink_config.blink_count)
                    {
                        Enter_Blink_State(BLINK_STATE_IDLE);
                    }
                    else
                    {
                        // 继续下一次闪烁
                        Enter_Blink_State(BLINK_STATE_ON);
                    }
                }
                else
                {
                    // 无限次闪烁，继续下一次
                    Enter_Blink_State(BLINK_STATE_ON);
                }
            }
            break;
            
        default:
            // 异常状态，复位到空闲状态
            Enter_Blink_State(BLINK_STATE_IDLE);
            break;
    }
}

/**
  * @brief  配置LED闪烁参数
  * @param  on_time: LED亮的时间（单位：50ms）
  * @param  off_time: LED灭的时间（单位：50ms）
  * @param  blink_count: 闪烁次数，0表示无限次闪烁
  * @retval None
  * @note   on_time和off_time的最小值为1（50ms）
  */
void Module_Config(uint16_t on_time, uint16_t off_time, uint16_t blink_count)
{
    // 参数有效性检查
    if (on_time == 0) on_time = 1;
    if (off_time == 0) off_time = 1;
    
    // 保存配置参数
    blink_config.on_time = on_time;
    blink_config.off_time = off_time;
    blink_config.blink_count = blink_count;
    
    // 初始化闪烁计数
    blink_counter = 0;
    
    // 如果配置为非0次闪烁，启动闪烁
    if (blink_count > 0)
    {
        Enter_Blink_State(BLINK_STATE_ON);
    }
}

/**
  * @brief  停止LED闪烁
  * @param  None
  * @retval None
  */
void Module_Stop(void)
{
    Enter_Blink_State(BLINK_STATE_IDLE);
}

/**
  * @brief  获取当前模块状态
  * @param  None
  * @retval 当前状态
  */
Blink_State_t Module_Get_State(void)
{
    return blink_state;
}

/**
  * @brief  私有函数：进入新的闪烁状态
  * @param  new_state: 要进入的新状态
  * @retval None
  */
static void Enter_Blink_State(Blink_State_t new_state)
{
    // 退出当前状态的处理
    switch (blink_state)
    {
        case BLINK_STATE_ON:
            // 如果需要从亮状态切换，先关闭LED
            if (new_state != BLINK_STATE_ON)
            {
                LED_Off();
            }
            break;
            
        case BLINK_STATE_OFF:
            // 如果需要从灭状态切换，先打开LED
            if (new_state == BLINK_STATE_ON)
            {
                LED_On();
            }
            break;
            
        default:
            break;
    }
    
    // 进入新状态的处理
    switch (new_state)
    {
        case BLINK_STATE_IDLE:
            LED_Off();          // 确保LED熄灭
            timer_counter = 0;  // 清空计时器
            blink_counter = 0;  // 清空闪烁计数
            break;
            
        case BLINK_STATE_ON:
            LED_On();           // 点亮LED
            timer_counter = 0;  // 重置计时器
            break;
            
        case BLINK_STATE_OFF:
            LED_Off();          // 熄灭LED
            timer_counter = 0;  // 重置计时器
            break;
    }
    
    // 更新状态
    blink_state = new_state;
}

/**
  * @brief  检查模块是否处于空闲状态
  * @param  None
  * @retval 1: 空闲，0: 忙
  */
uint8_t Module_Is_Idle(void)
{
    return (blink_state == BLINK_STATE_IDLE);
}

/**
  * @brief  启动LED闪烁（使用上次配置的参数）
  * @param  None
  * @retval None
  */
void Module_Start(void)
{
    if (blink_config.blink_count > 0)
    {
        blink_counter = 0;
        Enter_Blink_State(BLINK_STATE_ON);
    }
}