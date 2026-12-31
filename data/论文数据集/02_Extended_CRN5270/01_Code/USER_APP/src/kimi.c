/******************************************************************************
 * @file    led_blink_module.h
 * @brief   LED闪烁控制模块
 *          支持配置亮时间、灭时间、闪烁次数
 *          采用50ms时基，非阻塞状态机实现
 * @author  Kimi
 * @date    2025-12-22
 ******************************************************************************/

#ifndef LED_BLINK_MODULE_H
#define LED_BLINK_MODULE_H

/******************************************************************************
 * 包含头文件
 ******************************************************************************/
#include <stdint.h>         // 标准整数类型
#include <stdbool.h>        // 标准布尔类型

/******************************************************************************
 * 宏定义
 ******************************************************************************/
#define LED_BLINK_MODULE_OK       (0)     /**< 操作成功 */
#define LED_BLINK_MODULE_ERROR    (-1)    /**< 操作失败 */

/******************************************************************************
 * 类型定义
 ******************************************************************************/

/**
 * @brief 模块状态定义
 * @note  内部状态，用于状态机控制
 */
typedef enum _LedBlinkModuleState {
    BLINK_STATE_IDLE = 0,       /**< 空闲状态 */
    BLINK_STATE_LED_ON,         /**< LED点亮状态 */
    BLINK_STATE_LED_OFF,        /**< LED熄灭状态 */
    BLINK_STATE_COUNT_DELAY,    /**< 计数延时状态 */
    BLINK_STATE_DONE            /**< 闪烁完成状态 */
} LedBlinkModuleState_t;

/**
 * @brief LED闪烁配置结构体
 * @note  包含闪烁的所有配置参数
 */
typedef struct _LedBlinkConfig {
    uint16_t on_time_ms;        /**< LED点亮时间（毫秒） */
    uint16_t off_time_ms;       /**< LED熄灭时间（毫秒） */
    uint16_t blink_count;       /**< 闪烁次数（0表示无限闪烁） */
} LedBlinkConfig_t;

/******************************************************************************
 * 函数接口
 ******************************************************************************/

/**
 * @brief LED闪烁模块主循环函数（状态机）
 * @note  需要在主循环中周期性调用（推荐50ms周期）
 *        该函数实现非阻塞式状态机控制
 * @retval None
 */
void Module_Mainloop(void);

/**
 * @brief LED闪烁模块配置函数
 * @note  配置LED闪烁参数，配置后立即生效
 * @param[in] on   LED点亮时间（毫秒）
 * @param[in] off  LED熄灭时间（毫秒）
 * @param[in] count 闪烁次数（0表示无限闪烁）
 * @retval 0 成功，-1 失败
 */
int Module_Config(uint16_t on, uint16_t off, uint16_t count);

/**
 * @brief LED闪烁模块时基更新函数
 * @note  需要在50ms定时器中断中调用，更新模块时基
 *        如果使用RTOS，可在50ms软件定时器中调用
 * @retval None
 */
void Module_TimerBaseUpdate(void);

#endif /* LED_BLINK_MODULE_H */