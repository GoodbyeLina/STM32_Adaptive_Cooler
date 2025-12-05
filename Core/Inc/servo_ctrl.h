/**
 ******************************************************************************
 * @file           : servo_ctrl.h
 * @brief          : SG90 舵机控制驱动头文件 (窗户开关)
 * @attention      : 使用 GPIO + Software PWM 实现舵机控制
 *
 * 舵机控制引脚: PA5 (TIM2_CH1)
 * 舵机工作频率: 50Hz (PWM 周期 20ms)
 * 脉宽范围: 1-2ms
 *   - 0°:   1.0ms (脉宽比 5%)
 *   - 90°:  1.5ms (脉宽比 7.5%)
 *   - 180°: 2.0ms (脉宽比 10%)
 *
 * 应用场景: 自动窗户开关
 *   - 0°:   窗户关闭
 *   - 180°: 窗户打开
 *
 ******************************************************************************
 */

#ifndef __SERVO_CTRL_H
#define __SERVO_CTRL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"

/* ================================ 数据类型 ================================ */

/**
 * @brief 舵机状态枚举
 */
typedef enum {
    SERVO_POSITION_CLOSED = 0,    /*!< 窗户关闭 (0°) */
    SERVO_POSITION_HALF = 90,     /*!< 半开状态 (90°) */
    SERVO_POSITION_OPEN = 180     /*!< 窗户打开 (180°) */
} SERVO_Position_t;

/**
 * @brief 舵机工作模式
 */
typedef enum {
    SERVO_MODE_MANUAL = 0,        /*!< 手动模式 - 直接设置角度 */
    SERVO_MODE_AUTO_TEMP = 1,     /*!< 自动模式 - 根据温度自动开关 */
    SERVO_MODE_DISABLED = 2       /*!< 禁用模式 - 舵机不动作 */
} SERVO_Mode_t;

/**
 * @brief 舵机状态结构体
 */
typedef struct {
    uint8_t position;             /*!< 当前位置 (0-180°) */
    SERVO_Mode_t mode;            /*!< 工作模式 */
    uint8_t is_moving;            /*!< 是否正在移动 */
    float trigger_temp_open;      /*!< 自动打开的温度阈值 */
    float trigger_temp_close;     /*!< 自动关闭的温度阈值 */
    uint16_t move_time;           /*!< 舵机转动时间 (ms) */
} SERVO_Status_t;

/* ================================ 常量定义 ================================ */

/* 舵机控制引脚 */
#define SERVO_PORT      GPIOA
#define SERVO_PIN       GPIO_PIN_5  /* PA5 */
#define SERVO_TIM       TIM2
#define SERVO_CHANNEL   TIM_CHANNEL_1

/* PWM 参数 */
#define SERVO_PWM_PERIOD    20000  /*!< PWM 周期: 20ms (50Hz 频率) */
#define SERVO_PWM_FREQ      50     /*!< 舵机频率: 50Hz */

/* 脉宽范围 (单位: us) */
#define SERVO_PULSE_MIN     1000   /*!< 最小脉宽: 1.0ms (0°) */
#define SERVO_PULSE_MID     1500   /*!< 中间脉宽: 1.5ms (90°) */
#define SERVO_PULSE_MAX     2000   /*!< 最大脉宽: 2.0ms (180°) */

/* 转动时间 (单位: ms) */
#define SERVO_MOVE_TIME     1000   /*!< 舵机从一端转到另一端的时间 */

/* 温度阈值 (自动模式) */
#define SERVO_TEMP_OPEN_DEFAULT     38.0f   /*!< 默认打开温度 */
#define SERVO_TEMP_CLOSE_DEFAULT    28.0f   /*!< 默认关闭温度 */

/* ================================ 公开 API ================================ */

/**
 * @brief 初始化舵机驱动
 * @param None
 * @return 0: 成功, 其他: 失败
 */
uint8_t SERVO_Init(void);

/**
 * @brief 舵机转到指定角度 (单位: 度, 范围: 0-180)
 * @param angle: 目标角度 (0-180°)
 * @return 0: 成功, 1: 参数错误
 */
uint8_t SERVO_SetPosition(uint8_t angle);

/**
 * @brief 获取当前舵机位置
 * @param None
 * @return 当前角度 (0-180°)
 */
uint8_t SERVO_GetPosition(void);

/**
 * @brief 舵机转到预设位置
 * @param position: 预设位置 (SERVO_Position_t)
 * @return 0: 成功, 1: 参数错误
 */
uint8_t SERVO_SetPositionPreset(SERVO_Position_t position);

/**
 * @brief 打开窗户 (180°)
 * @param None
 * @return 0: 成功, 1: 失败
 */
uint8_t SERVO_OpenWindow(void);

/**
 * @brief 关闭窗户 (0°)
 * @param None
 * @return 0: 成功, 1: 失败
 */
uint8_t SERVO_CloseWindow(void);

/**
 * @brief 窗户半开 (90°)
 * @param None
 * @return 0: 成功, 1: 失败
 */
uint8_t SERVO_HalfOpenWindow(void);

/**
 * @brief 设置舵机工作模式
 * @param mode: 工作模式 (SERVO_Mode_t)
 * @return 0: 成功, 1: 参数错误
 */
uint8_t SERVO_SetMode(SERVO_Mode_t mode);

/**
 * @brief 获取舵机工作模式
 * @param None
 * @return 当前工作模式
 */
SERVO_Mode_t SERVO_GetMode(void);

/**
 * @brief 自动温度控制 (需要在循环中调用)
 * @param temperature: 当前温度 (单位: °C)
 * @return 0: 成功, 1: 失败
 * @note 根据温度自动打开或关闭窗户
 *       T > trigger_temp_open: 打开窗户 (180°)
 *       T < trigger_temp_close: 关闭窗户 (0°)
 */
uint8_t SERVO_AutoControl(float temperature);

/**
 * @brief 设置自动控制的温度阈值
 * @param temp_open: 打开窗户的温度阈值
 * @param temp_close: 关闭窗户的温度阈值
 * @return 0: 成功, 1: 参数错误
 */
uint8_t SERVO_SetAutoThreshold(float temp_open, float temp_close);

/**
 * @brief 获取舵机状态
 * @param status: 输出参数, 用于保存舵机状态
 * @return 0: 成功, 1: 参数错误
 */
uint8_t SERVO_GetStatus(SERVO_Status_t *status);

/**
 * @brief PWM 脉宽处理函数 (需要在中断中调用, 周期 1ms)
 * @param None
 * @return None
 * @note 用于软件 PWM 生成, 需要在 SysTick 中断中以 1ms 周期调用
 */
void SERVO_PWM_Process(void);

/**
 * @brief 直接控制舵机 GPIO 输出
 * @param pulse_width: PWM 脉宽 (单位: us, 范围: 1000-2000)
 * @return 0: 成功, 1: 参数错误
 */
uint8_t SERVO_ControlDirect(uint16_t pulse_width);

/**
 * @brief 获取舵机是否在运动中
 * @param None
 * @return 1: 正在运动, 0: 停止
 */
uint8_t SERVO_IsMoving(void);

/**
 * @brief 等待舵机运动完成
 * @param timeout: 超时时间 (单位: ms)
 * @return 0: 运动完成, 1: 超时
 */
uint8_t SERVO_WaitMove(uint16_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* __SERVO_CTRL_H */

/**
 * ============================================================================
 * 使用示例
 * ============================================================================
 *
 * 【示例 1】初始化和基本控制
 * ```c
 * SERVO_Init();
 * SERVO_SetMode(SERVO_MODE_MANUAL);
 * SERVO_OpenWindow();   // 打开窗户
 * SERVO_WaitMove(1500); // 等待舵机运动完成
 * SERVO_CloseWindow();  // 关闭窗户
 * ```
 *
 * 【示例 2】自动温度控制
 * ```c
 * SERVO_Init();
 * SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
 * SERVO_SetAutoThreshold(38.0f, 28.0f); // 38°C 打开, 28°C 关闭
 *
 * // 在主循环中
 * SERVO_AutoControl(current_temperature);
 * ```
 *
 * 【示例 3】手动设置角度
 * ```c
 * SERVO_Init();
 * SERVO_SetMode(SERVO_MODE_MANUAL);
 * SERVO_SetPosition(45);  // 设置到 45°
 * SERVO_SetPosition(135); // 设置到 135°
 * ```
 *
 * 【示例 4】预设位置
 * ```c
 * SERVO_Init();
 * SERVO_SetPositionPreset(SERVO_POSITION_CLOSED); // 关闭
 * SERVO_SetPositionPreset(SERVO_POSITION_HALF);   // 半开
 * SERVO_SetPositionPreset(SERVO_POSITION_OPEN);   // 打开
 * ```
 *
 * ============================================================================
 */
