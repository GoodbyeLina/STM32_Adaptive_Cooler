/**
 * @file ptc_heater.h
 * @brief PTC 加热片驱动 - 头文件
 * @details
 *   • 通过 PWM 信号控制 PTC 加热片加热功率
 *   • PWM 频率: 10kHz
 *   • 占空比范围: 0-100%
 *   • 温度控制: 基于 AHT20 传感器读数
 *   • 目标温度: 35°C
 *   • 超温报警: 50°C
 * 
 * @author STM32 Team
 * @date 2025-12-04
 */

#ifndef __PTC_HEATER_H
#define __PTC_HEATER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @defgroup PTC_Heater_Constants PTC 加热片常量
 * @{
 */
#define PTC_PWM_FREQUENCY       (10000)           /*!< PWM 频率: 10kHz */
#define PTC_TARGET_TEMP         (35.0f)           /*!< 目标温度: 35°C */
#define PTC_ALARM_TEMP          (50.0f)           /*!< 超温报警温度: 50°C */
#define PTC_TEMP_HYSTERESIS     (2.0f)            /*!< 温度滞后: ±2°C (防止震荡) */
#define PTC_MAX_DUTY_CYCLE      (100)             /*!< 最大占空比: 100% */
#define PTC_MIN_DUTY_CYCLE      (0)               /*!< 最小占空比: 0% */
#define PTC_DUTY_STEP           (5)               /*!< 占空比调整步长: 5% */
#define PTC_CONTROL_INTERVAL    (500)             /*!< 控制更新间隔: 500ms */
/** @} */

/**
 * @defgroup PTC_Heater_Enums PTC 加热片枚举
 * @{
 */

/**
 * @enum PTC_Mode_t
 * @brief PTC 工作模式
 */
typedef enum {
    PTC_MODE_DISABLED = 0,                        /*!< 禁用模式 */
    PTC_MODE_MANUAL = 1,                          /*!< 手动模式 (直接设置占空比) */
    PTC_MODE_AUTO_TEMP = 2,                       /*!< 自动温度控制模式 */
} PTC_Mode_t;

/**
 * @enum PTC_Status_t
 * @brief PTC 状态
 */
typedef enum {
    PTC_STATUS_IDLE = 0,                          /*!< 空闲状态 */
    PTC_STATUS_HEATING = 1,                       /*!< 加热中 */
    PTC_STATUS_MAINTAINING = 2,                   /*!< 保温中 */
    PTC_STATUS_ALARM = 3,                         /*!< 超温报警 */
} PTC_Status_t;

/** @} */

/**
 * @defgroup PTC_Heater_Structs PTC 加热片结构体
 * @{
 */

/**
 * @struct PTC_Config_t
 * @brief PTC 配置结构体
 */
typedef struct {
    PTC_Mode_t mode;                              /*!< 工作模式 */
    uint8_t duty_cycle;                           /*!< 当前占空比 (0-100%) */
    uint8_t target_duty;                          /*!< 目标占空比 */
    float target_temp;                            /*!< 目标温度 (°C) */
    float alarm_temp;                             /*!< 报警温度 (°C) */
    float current_temp;                           /*!< 当前温度 (°C) */
    PTC_Status_t status;                          /*!< 当前状态 */
    uint32_t last_update_time;                    /*!< 上次更新时间 (ms) */
    bool is_alarm;                                /*!< 是否超温报警 */
    uint32_t heating_time;                        /*!< 加热持续时间 (ms) */
} PTC_Config_t;

/** @} */

/**
 * @defgroup PTC_Heater_Functions PTC 加热片公开函数
 * @{
 */

/**
 * @brief 初始化 PTC 加热片驱动
 * @details
 *   • 配置 PWM 引脚 (PA8)
 *   • 配置 TIM1 10kHz PWM
 *   • 初始化占空比为 0%
 *   • 设置目标温度 35°C
 *   • 设置报警温度 50°C
 * 
 * @return 
 *   - 0: 初始化成功
 *   - -1: 初始化失败
 * 
 * @example
 * @code
 *   if (PTC_Init() == 0) {
 *       printf("PTC heater initialized successfully\r\n");
 *   }
 * @endcode
 */
int PTC_Init(void);

/**
 * @brief 设置 PTC 工作模式
 * @param mode 工作模式 (DISABLED / MANUAL / AUTO_TEMP)
 * @return 
 *   - 0: 成功
 *   - -1: 参数错误
 * 
 * @example
 * @code
 *   // 自动温度控制
 *   PTC_SetMode(PTC_MODE_AUTO_TEMP);
 *   
 *   // 手动占空比控制
 *   PTC_SetMode(PTC_MODE_MANUAL);
 *   PTC_SetDutyCycle(50);  // 50% 占空比
 * @endcode
 */
int PTC_SetMode(PTC_Mode_t mode);

/**
 * @brief 获取当前工作模式
 * @return 当前工作模式
 */
PTC_Mode_t PTC_GetMode(void);

/**
 * @brief 设置占空比 (手动模式)
 * @param duty_cycle 占空比 (0-100%)
 * @return 
 *   - 0: 成功
 *   - -1: 参数超出范围
 * 
 * @details
 *   • 仅在 MANUAL 模式下有效
 *   • 占空比范围: 0-100%
 *   • 0% = 关闭加热
 *   • 100% = 全功率加热
 * 
 * @example
 * @code
 *   PTC_SetDutyCycle(75);  // 设置 75% 占空比
 * @endcode
 */
int PTC_SetDutyCycle(uint8_t duty_cycle);

/**
 * @brief 获取当前占空比
 * @return 占空比 (0-100%)
 */
uint8_t PTC_GetDutyCycle(void);

/**
 * @brief 自动温度控制 (自动模式)
 * @param current_temp 当前温度 (来自 AHT20 传感器, °C)
 * @return 
 *   - 0: 控制成功
 *   - -1: 模式错误或参数无效
 * 
 * @details
 *   • 必须在 AUTO_TEMP 模式下调用
 *   • 每 500ms 调用一次最佳
 *   • 控制逻辑:
 *     - T < 35°C: 逐步增加占空比 (每次 +5%)
 *     - T > 35°C: 逐步减少占空比 (每次 -5%)
 *     - T = 35±2°C: 保持当前占空比
 *   • 温度 > 50°C: 触发超温报警 (占空比设为 0%)
 * 
 * @example
 * @code
 *   PTC_SetMode(PTC_MODE_AUTO_TEMP);
 *   
 *   while (1) {
 *       float temp = AHT20_ReadTemp();  // 读取温度
 *       PTC_AutoControl(temp);          // 自动控制
 *       HAL_Delay(500);                 // 500ms 更新一次
 *   }
 * @endcode
 */
int PTC_AutoControl(float current_temp);

/**
 * @brief 设置目标温度
 * @param temp_target 目标温度 (°C)
 * @return 
 *   - 0: 成功
 *   - -1: 参数无效
 */
int PTC_SetTargetTemp(float temp_target);

/**
 * @brief 获取目标温度
 * @return 目标温度 (°C)
 */
float PTC_GetTargetTemp(void);

/**
 * @brief 设置报警温度
 * @param temp_alarm 报警温度 (°C)
 * @return 
 *   - 0: 成功
 *   - -1: 参数无效
 */
int PTC_SetAlarmTemp(float temp_alarm);

/**
 * @brief 获取报警温度
 * @return 报警温度 (°C)
 */
float PTC_GetAlarmTemp(void);

/**
 * @brief 获取 PTC 当前状态
 * @param config 指向状态结构体的指针
 * @return 
 *   - 0: 成功
 *   - -1: 参数为 NULL
 * 
 * @example
 * @code
 *   PTC_Config_t config;
 *   PTC_GetConfig(&config);
 *   printf("Duty: %d%%, Temp: %.1f°C, Status: %d\r\n", 
 *          config.duty_cycle, config.current_temp, config.status);
 * @endcode
 */
int PTC_GetConfig(PTC_Config_t *config);

/**
 * @brief 检查是否发生超温报警
 * @return 
 *   - true: 已报警
 *   - false: 正常
 * 
 * @example
 * @code
 *   if (PTC_IsAlarmed()) {
 *       printf("Temperature alarm: %.1f°C (limit: 50°C)\r\n", 
 *              current_temp);
 *       // 处理报警
 *   }
 * @endcode
 */
bool PTC_IsAlarmed(void);

/**
 * @brief 清除超温报警
 * @return 
 *   - 0: 清除成功
 *   - -1: 温度仍超过报警限制
 * 
 * @example
 * @code
 *   if (current_temp < 48.0f) {
 *       PTC_ClearAlarm();  // 清除报警 (允许温度略低于报警值)
 *   }
 * @endcode
 */
int PTC_ClearAlarm(void);

/**
 * @brief 关闭加热 (占空比设为 0%)
 * @return 
 *   - 0: 成功
 */
int PTC_Off(void);

/**
 * @brief 启用全功率加热 (占空比设为 100%)
 * @return 
 *   - 0: 成功
 */
int PTC_On(void);

/**
 * @brief PWM 中断处理函数 (1ms 调用一次)
 * @details
 *   • 由 SysTick 中断 (1ms) 调用
 *   • 生成 PWM 信号驱动加热片
 *   • 内部使用，不需要用户调用
 * 
 * @note 请在 stm32f4xx_it.c 的 SysTick_Handler 中调用此函数
 * @internal
 */
void PTC_PWM_Process(void);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* __PTC_HEATER_H */
