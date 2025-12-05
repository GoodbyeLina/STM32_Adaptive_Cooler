/**
 ******************************************************************************
 * @file           : servo_ctrl.c
 * @brief          : SG90 舵机控制驱动实现 (窗户开关)
 * @attention      : 使用 GPIO + Software PWM 实现舵机控制
 *
 ******************************************************************************
 */

#include "servo_ctrl.h"
#include "main.h"
#include "string.h"

/* ================================ 私有变量 ================================ */

/**
 * @brief 舵机状态结构体 (静态全局)
 */
static SERVO_Status_t servo_status = {
    .position = 0,
    .mode = SERVO_MODE_MANUAL,
    .is_moving = 0,
    .trigger_temp_open = SERVO_TEMP_OPEN_DEFAULT,
    .trigger_temp_close = SERVO_TEMP_CLOSE_DEFAULT,
    .move_time = SERVO_MOVE_TIME
};

/**
 * @brief PWM 计数器 (软件 PWM)
 */
static uint16_t pwm_counter = 0;

/**
 * @brief PWM 脉宽 (单位: us)
 */
static uint16_t pwm_pulse_width = SERVO_PULSE_MIN;

/**
 * @brief 目标角度 (用于平滑过渡)
 */
static uint8_t target_angle = 0;

/**
 * @brief 舵机移动计时器
 */
static uint16_t move_timer = 0;

/* ================================ 私有函数 ================================ */

/**
 * @brief 将角度转换为 PWM 脉宽
 * @param angle: 角度 (0-180°)
 * @return PWM 脉宽 (单位: us)
 *
 * 脉宽计算:
 *   pulse = SERVO_PULSE_MIN + (angle / 180.0) * (SERVO_PULSE_MAX - SERVO_PULSE_MIN)
 *   pulse = 1000 + (angle / 180.0) * 1000
 */
static uint16_t servo_angle_to_pulse(uint8_t angle)
{
    if (angle > 180) angle = 180;
    
    uint16_t pulse = SERVO_PULSE_MIN + (angle * (SERVO_PULSE_MAX - SERVO_PULSE_MIN)) / 180;
    
    if (pulse < SERVO_PULSE_MIN) pulse = SERVO_PULSE_MIN;
    if (pulse > SERVO_PULSE_MAX) pulse = SERVO_PULSE_MAX;
    
    return pulse;
}

/**
 * @brief 将 PWM 脉宽转换为角度
 * @param pulse: PWM 脉宽 (单位: us)
 * @return 角度 (0-180°)
 */
static uint8_t servo_pulse_to_angle(uint16_t pulse)
{
    if (pulse < SERVO_PULSE_MIN) pulse = SERVO_PULSE_MIN;
    if (pulse > SERVO_PULSE_MAX) pulse = SERVO_PULSE_MAX;
    
    uint8_t angle = (uint8_t)((pulse - SERVO_PULSE_MIN) * 180 / (SERVO_PULSE_MAX - SERVO_PULSE_MIN));
    
    return angle;
}

/* ================================ 公开 API 实现 ================================ */

/**
 * @brief 初始化舵机驱动
 */
uint8_t SERVO_Init(void)
{
    /* 初始化 GPIO 为输出模式 */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    GPIO_InitStruct.Pin = SERVO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    
    HAL_GPIO_Init(SERVO_PORT, &GPIO_InitStruct);
    
    /* 初始化状态 */
    servo_status.position = 0;
    servo_status.mode = SERVO_MODE_MANUAL;
    servo_status.is_moving = 0;
    servo_status.trigger_temp_open = SERVO_TEMP_OPEN_DEFAULT;
    servo_status.trigger_temp_close = SERVO_TEMP_CLOSE_DEFAULT;
    servo_status.move_time = SERVO_MOVE_TIME;
    
    pwm_counter = 0;
    pwm_pulse_width = servo_angle_to_pulse(0);
    target_angle = 0;
    move_timer = 0;
    
    /* GPIO 初始设置为低电平 */
    HAL_GPIO_WritePin(SERVO_PORT, SERVO_PIN, GPIO_PIN_RESET);
    
    return 0;
}

/**
 * @brief 舵机转到指定角度
 */
uint8_t SERVO_SetPosition(uint8_t angle)
{
    /* 参数检查 */
    if (angle > 180) {
        return 1;
    }
    
    /* 设置目标角度 */
    target_angle = angle;
    servo_status.is_moving = 1;
    move_timer = servo_status.move_time;
    
    return 0;
}

/**
 * @brief 获取当前舵机位置
 */
uint8_t SERVO_GetPosition(void)
{
    return servo_status.position;
}

/**
 * @brief 舵机转到预设位置
 */
uint8_t SERVO_SetPositionPreset(SERVO_Position_t position)
{
    return SERVO_SetPosition((uint8_t)position);
}

/**
 * @brief 打开窗户 (180°)
 */
uint8_t SERVO_OpenWindow(void)
{
    return SERVO_SetPosition(180);
}

/**
 * @brief 关闭窗户 (0°)
 */
uint8_t SERVO_CloseWindow(void)
{
    return SERVO_SetPosition(0);
}

/**
 * @brief 窗户半开 (90°)
 */
uint8_t SERVO_HalfOpenWindow(void)
{
    return SERVO_SetPosition(90);
}

/**
 * @brief 设置舵机工作模式
 */
uint8_t SERVO_SetMode(SERVO_Mode_t mode)
{
    if (mode > SERVO_MODE_DISABLED) {
        return 1;
    }
    
    servo_status.mode = mode;
    return 0;
}

/**
 * @brief 获取舵机工作模式
 */
SERVO_Mode_t SERVO_GetMode(void)
{
    return servo_status.mode;
}

/**
 * @brief 自动温度控制
 */
uint8_t SERVO_AutoControl(float temperature)
{
    /* 仅在自动模式下工作 */
    if (servo_status.mode != SERVO_MODE_AUTO_TEMP) {
        return 0;
    }
    
    /* 根据温度自动打开或关闭窗户 */
    if (temperature > servo_status.trigger_temp_open) {
        /* 温度过高，打开窗户 */
        SERVO_OpenWindow();
    } else if (temperature < servo_status.trigger_temp_close) {
        /* 温度合适，关闭窗户 */
        SERVO_CloseWindow();
    }
    /* 在 trigger_temp_close 和 trigger_temp_open 之间，保持当前状态 */
    
    return 0;
}

/**
 * @brief 设置自动控制的温度阈值
 */
uint8_t SERVO_SetAutoThreshold(float temp_open, float temp_close)
{
    /* 参数检查 */
    if (temp_open <= temp_close) {
        return 1;
    }
    
    servo_status.trigger_temp_open = temp_open;
    servo_status.trigger_temp_close = temp_close;
    
    return 0;
}

/**
 * @brief 获取舵机状态
 */
uint8_t SERVO_GetStatus(SERVO_Status_t *status)
{
    if (status == NULL) {
        return 1;
    }
    
    memcpy(status, &servo_status, sizeof(SERVO_Status_t));
    return 0;
}

/**
 * @brief PWM 脉宽处理函数 (1ms 周期)
 * 
 * PWM 生成原理:
 *   - 周期: 20ms (50Hz 频率)
 *   - 脉宽: 1-2ms (对应舵机角度 0-180°)
 *   - 实现: 在 20ms 周期内, 前 pulse_width 时间输出高电平, 后面输出低电平
 */
void SERVO_PWM_Process(void)
{
    /* 处理舵机平滑移动 */
    if (servo_status.is_moving && move_timer > 0) {
        move_timer--;
        
        /* 计算当前应该的角度 (线性插值) */
        uint16_t elapsed = servo_status.move_time - move_timer;
        uint8_t current_angle;
        
        if (target_angle > servo_status.position) {
            /* 正向转动 */
            current_angle = servo_status.position + 
                           (target_angle - servo_status.position) * elapsed / servo_status.move_time;
        } else {
            /* 反向转动 */
            current_angle = servo_status.position - 
                           (servo_status.position - target_angle) * elapsed / servo_status.move_time;
        }
        
        /* 更新 PWM 脉宽 */
        pwm_pulse_width = servo_angle_to_pulse(current_angle);
        
        /* 运动完成 */
        if (move_timer == 0) {
            servo_status.position = target_angle;
            servo_status.is_moving = 0;
        }
    }
    
    /* PWM 信号生成 (20ms 周期) */
    pwm_counter++;
    
    if (pwm_counter >= SERVO_PWM_PERIOD) {
        pwm_counter = 0;
    }
    
    /* 根据脉宽设置 GPIO */
    if (pwm_counter < pwm_pulse_width) {
        /* 脉宽期间输出高电平 */
        HAL_GPIO_WritePin(SERVO_PORT, SERVO_PIN, GPIO_PIN_SET);
    } else {
        /* 脉宽之后输出低电平 */
        HAL_GPIO_WritePin(SERVO_PORT, SERVO_PIN, GPIO_PIN_RESET);
    }
}

/**
 * @brief 直接控制舵机 GPIO 输出
 */
uint8_t SERVO_ControlDirect(uint16_t pulse_width)
{
    /* 参数检查 */
    if (pulse_width < SERVO_PULSE_MIN || pulse_width > SERVO_PULSE_MAX) {
        return 1;
    }
    
    pwm_pulse_width = pulse_width;
    servo_status.position = servo_pulse_to_angle(pulse_width);
    
    return 0;
}

/**
 * @brief 获取舵机是否在运动中
 */
uint8_t SERVO_IsMoving(void)
{
    return servo_status.is_moving;
}

/**
 * @brief 等待舵机运动完成
 */
uint8_t SERVO_WaitMove(uint16_t timeout)
{
    uint16_t elapsed = 0;
    
    while (servo_status.is_moving && elapsed < timeout) {
        HAL_Delay(1);
        elapsed++;
    }
    
    if (servo_status.is_moving) {
        return 1;  /* 超时 */
    }
    
    return 0;  /* 运动完成 */
}

/**
 * ============================================================================
 * 注意事项
 * ============================================================================
 *
 * 1. PWM 处理函数需要在 SysTick 中断中以 1ms 周期调用:
 *    void SysTick_Handler(void) {
 *        HAL_IncTick();
 *        SERVO_PWM_Process();  // 添加此行
 *    }
 *
 * 2. 舵机控制引脚 PA5 需要在 STM32CubeMX 中配置为通用输出
 *
 * 3. 舵机需要独立的 5V 电源供应, 不能与 MCU 共用 3.3V 电源
 *
 * 4. 建议在舵机电源端并联 100-470μF 电解电容, 防止突发电流
 *
 * 5. 舵机信号线需要用 1kΩ 限流电阻保护 GPIO
 *
 * 6. 自动温度控制时, 需要在主循环中调用 SERVO_AutoControl(temperature)
 *
 * ============================================================================
 */
