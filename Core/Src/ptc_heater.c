/**
 * @file ptc_heater.c
 * @brief PTC 加热片驱动 - 实现文件
 * @details
 *   • 通过 PA8 (TIM1_CH1) PWM 控制 PTC 加热功率
 *   • PWM 频率: 10kHz (100μs 周期)
 *   • 占空比: 0-100% (每 5% 一级)
 *   • 自动温度控制算法
 * 
 * @author STM32 Team
 * @date 2025-12-04
 */

#include "ptc_heater.h"
#include "aht20.h"
#include "stm32f4xx_hal.h"
#include <string.h>

/**
 * @defgroup PTC_Heater_Static_Vars 静态变量
 * @{
 */

/** PTC 驱动配置结构体 */
static PTC_Config_t ptc_config = {
    .mode = PTC_MODE_DISABLED,
    .duty_cycle = 0,
    .target_duty = 0,
    .target_temp = PTC_TARGET_TEMP,
    .alarm_temp = PTC_ALARM_TEMP,
    .current_temp = 0.0f,
    .status = PTC_STATUS_IDLE,
    .last_update_time = 0,
    .is_alarm = false,
    .heating_time = 0,
};

/** PWM 处理计数器 (用于生成 10kHz PWM 波形) */
static uint16_t pwm_counter = 0;

/** PWM 占空比对应的高电平时间 (μs) */
static uint16_t pwm_high_time = 0;

/** PWM 周期时间 (100μs for 10kHz) */
#define PWM_PERIOD_US (100)

/** @} */

/**
 * @defgroup PTC_Heater_Private_Functions 私有函数
 * @{
 */

/**
 * @brief 计算占空比对应的高电平时间
 * @param duty_cycle 占空比 (0-100%)
 * @return 高电平时间 (单位: μs)
 */
static uint16_t ptc_duty_to_high_time(uint8_t duty_cycle)
{
    // PWM 周期 = 100μs (10kHz)
    // 高电平时间 = 周期 × 占空比 / 100
    // 例如: 占空比 50% → 高电平时间 = 100 × 50 / 100 = 50μs
    return (PWM_PERIOD_US * duty_cycle) / 100;
}

/**
 * @brief 获取当前系统时间 (毫秒)
 * @return 系统时间 (ms)
 */
static uint32_t ptc_get_tick(void)
{
    return HAL_GetTick();
}

/**
 * @brief 初始化 PWM 引脚
 * @return 
 *   - 0: 成功
 *   - -1: 失败
 */
static int ptc_pwm_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};

    // 启用 GPIOA 时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    // 启用 TIM1 时钟
    __HAL_RCC_TIM1_CLK_ENABLE();

    // 配置 PA8 为 PWM 输出
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;           // 推挽式输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM1;        // PA8 连接到 TIM1_CH1
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 配置 TIM1 为 10kHz PWM
    // STM32F407 APB2 时钟 = 84MHz
    // 预分频器: 84-1 = 83, 使时钟 = 1MHz (1μs 一个计数)
    // 自动重装值: 100-1 = 99, 周期 = 100μs (10kHz)
    
    TIM_HandleTypeDef htim1;
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 83;              // 预分频: 84MHz / 84 = 1MHz
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 99;                 // 自动重装值: 1MHz / 100 = 10kHz
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;

    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK) {
        return -1;
    }

    // 配置 PWM 通道 1 (PA8)
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;                    // 初始占空比 0%
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) {
        return -1;
    }

    // 启动 PWM
    if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK) {
        return -1;
    }

    return 0;
}

/**
 * @brief 更新 PWM 占空比
 * @param duty_cycle 占空比 (0-100%)
 */
static void ptc_update_pwm(uint8_t duty_cycle)
{
    // 计算高电平时间并更新 PWM
    // 对于 TIM1, 脉冲宽度 = Pulse / (Period+1)
    // Period = 99, 所以占空比 = Pulse / 100
    uint16_t pulse = duty_cycle;  // 直接用占空比值作为 Pulse
    
    TIM_HandleTypeDef htim1;
    htim1.Instance = TIM1;
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse);
    
    ptc_config.duty_cycle = duty_cycle;
}

/** @} */

/**
 * @defgroup PTC_Heater_Public_Functions 公开函数实现
 * @{
 */

int PTC_Init(void)
{
    // 初始化 PWM
    if (ptc_pwm_init() != 0) {
        return -1;
    }

    // 初始化配置
    ptc_config.mode = PTC_MODE_AUTO_TEMP;
    ptc_config.duty_cycle = 0;
    ptc_config.target_duty = 0;
    ptc_config.target_temp = PTC_TARGET_TEMP;
    ptc_config.alarm_temp = PTC_ALARM_TEMP;
    ptc_config.current_temp = 0.0f;
    ptc_config.status = PTC_STATUS_IDLE;
    ptc_config.last_update_time = ptc_get_tick();
    ptc_config.is_alarm = false;
    ptc_config.heating_time = 0;

    // 设置初始 PWM 为 0% (关闭)
    ptc_update_pwm(0);

    return 0;
}

int PTC_SetMode(PTC_Mode_t mode)
{
    if (mode > PTC_MODE_AUTO_TEMP) {
        return -1;
    }

    ptc_config.mode = mode;

    // 模式切换时的处理
    if (mode == PTC_MODE_DISABLED) {
        ptc_update_pwm(0);  // 禁用时关闭加热
        ptc_config.status = PTC_STATUS_IDLE;
    }

    return 0;
}

PTC_Mode_t PTC_GetMode(void)
{
    return ptc_config.mode;
}

int PTC_SetDutyCycle(uint8_t duty_cycle)
{
    if (duty_cycle > 100) {
        return -1;
    }

    if (ptc_config.mode != PTC_MODE_MANUAL) {
        return -1;  // 只在手动模式下有效
    }

    ptc_update_pwm(duty_cycle);
    ptc_config.target_duty = duty_cycle;

    return 0;
}

uint8_t PTC_GetDutyCycle(void)
{
    return ptc_config.duty_cycle;
}

int PTC_AutoControl(float current_temp)
{
    if (ptc_config.mode != PTC_MODE_AUTO_TEMP) {
        return -1;
    }

    // 更新当前温度
    ptc_config.current_temp = current_temp;

    // 检查超温报警
    if (current_temp >= ptc_config.alarm_temp) {
        ptc_config.is_alarm = true;
        ptc_config.status = PTC_STATUS_ALARM;
        ptc_update_pwm(0);  // 立即关闭加热
        return 0;
    }

    // 获取当前时间并检查控制间隔
    uint32_t current_time = ptc_get_tick();
    if (current_time - ptc_config.last_update_time < PTC_CONTROL_INTERVAL) {
        return 0;  // 未到更新时间
    }

    ptc_config.last_update_time = current_time;

    // 温度控制算法
    uint8_t new_duty = ptc_config.duty_cycle;

    if (current_temp < (ptc_config.target_temp - PTC_TEMP_HYSTERESIS)) {
        // 温度过低，增加占空比
        if (new_duty < 100) {
            new_duty += PTC_DUTY_STEP;
            if (new_duty > 100) new_duty = 100;
        }
        ptc_config.status = PTC_STATUS_HEATING;
        ptc_config.heating_time += PTC_CONTROL_INTERVAL;

    } else if (current_temp > (ptc_config.target_temp + PTC_TEMP_HYSTERESIS)) {
        // 温度过高，减少占空比
        if (new_duty > 0) {
            new_duty -= PTC_DUTY_STEP;
            if (new_duty < 0) new_duty = 0;
        }
        ptc_config.status = PTC_STATUS_HEATING;

    } else {
        // 温度在目标范围内，保持当前占空比
        ptc_config.status = PTC_STATUS_MAINTAINING;
    }

    // 更新 PWM
    ptc_update_pwm(new_duty);
    ptc_config.target_duty = new_duty;

    return 0;
}

int PTC_SetTargetTemp(float temp_target)
{
    if (temp_target < 0 || temp_target > 100) {
        return -1;  // 温度范围不合理
    }

    ptc_config.target_temp = temp_target;

    return 0;
}

float PTC_GetTargetTemp(void)
{
    return ptc_config.target_temp;
}

int PTC_SetAlarmTemp(float temp_alarm)
{
    if (temp_alarm < 0 || temp_alarm > 100) {
        return -1;
    }

    ptc_config.alarm_temp = temp_alarm;

    return 0;
}

float PTC_GetAlarmTemp(void)
{
    return ptc_config.alarm_temp;
}

int PTC_GetConfig(PTC_Config_t *config)
{
    if (config == NULL) {
        return -1;
    }

    memcpy(config, &ptc_config, sizeof(PTC_Config_t));

    return 0;
}

bool PTC_IsAlarmed(void)
{
    return ptc_config.is_alarm;
}

int PTC_ClearAlarm(void)
{
    // 只有在温度低于报警值 2°C 以上时才能清除报警
    if (ptc_config.current_temp >= (ptc_config.alarm_temp - 2.0f)) {
        return -1;  // 温度仍然过高，不能清除
    }

    ptc_config.is_alarm = false;

    return 0;
}

int PTC_Off(void)
{
    ptc_update_pwm(0);
    ptc_config.target_duty = 0;
    ptc_config.status = PTC_STATUS_IDLE;

    return 0;
}

int PTC_On(void)
{
    if (ptc_config.mode == PTC_MODE_DISABLED) {
        return -1;
    }

    ptc_update_pwm(100);
    ptc_config.target_duty = 100;
    ptc_config.status = PTC_STATUS_HEATING;

    return 0;
}

void PTC_PWM_Process(void)
{
    // 注: PWM 由 HAL_TIM 硬件自动生成
    // 此函数保留用于未来扩展或软件 PWM 实现
}

/** @} */
