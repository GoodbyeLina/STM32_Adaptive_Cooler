/**
  ******************************************************************************
  * @file    fan_ctrl.c
  * @author  STM32
  * @version V1.0
  * @date    2025-xx-xx
  * @brief   PWM 风扇驱动控制代码
  ******************************************************************************
  * @attention
  *
  * 风扇驱动通过 GPIO (PD0) 控制
  * 支持 PWM 速度调节 (0-100%)
  * 支持手动模式和自动温度控制模式
  *
  ******************************************************************************
  */

#include "fan_ctrl.h"
#include <string.h>

/* 风扇状态变量 */
static FAN_Status_t fan_status = {
    .mode = FAN_MODE_MANUAL,
    .speed_percent = 0,
    .rpm = 0,
    .is_running = 0,
    .trigger_temp = 35.0f,      /* 默认触发温度 35°C */
    .stop_temp = 30.0f           /* 默认停止温度 30°C */
};

/* PWM软件计时器变量 */
static uint16_t pwm_counter = 0;
static uint16_t pwm_pulse_width = 0;

/**
  * @brief  初始化风扇驱动 (GPIO方式)
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* 风扇控制引脚已在 MX_GPIO_Init 中初始化 */
    /* 这里只需要初始化状态 */
    fan_status.mode = FAN_MODE_MANUAL;
    fan_status.speed_percent = 0;
    fan_status.is_running = 0;
    
    /* 确保风扇初始状态为停止 */
    HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
    
    return 0;
}

/**
  * @brief  初始化风扇驱动 (PWM方式 - 如果有定时器)
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Init_PWM(void)
{
    /* 如果使用硬件PWM定时器，在此初始化 */
    /* 当前实现使用软件PWM */
    FAN_Init();
    return 0;
}

/**
  * @brief  设置风扇速度 (百分比 0-100%)
  * @param  speed_percent: 速度百分比
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetSpeed(uint8_t speed_percent)
{
    /* 限制速度范围 */
    if (speed_percent > 100) {
        speed_percent = 100;
    }
    
    /* 更新风扇状态 */
    fan_status.speed_percent = speed_percent;
    
    /* 计算 PWM 脉冲宽度 */
    pwm_pulse_width = (uint16_t)((speed_percent * FAN_PWM_PERIOD) / 100);
    
    /* 根据速度判断风扇是否运行 */
    if (speed_percent == 0) {
        fan_status.is_running = 0;
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
    } else {
        fan_status.is_running = 1;
        /* PWM 波形由 FAN_PWM_Process 函数生成 */
    }
    
    return 0;
}

/**
  * @brief  设置风扇速度等级
  * @param  level: 速度等级 (0-4)
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetSpeedLevel(FAN_SpeedLevel_t level)
{
    uint8_t speed_percent = 0;
    
    switch (level) {
        case FAN_SPEED_LEVEL_0:
            speed_percent = 0;      /* 停止 */
            break;
        case FAN_SPEED_LEVEL_1:
            speed_percent = 25;     /* 最低速 */
            break;
        case FAN_SPEED_LEVEL_2:
            speed_percent = 50;     /* 低速 */
            break;
        case FAN_SPEED_LEVEL_3:
            speed_percent = 75;     /* 中速 */
            break;
        case FAN_SPEED_LEVEL_4:
            speed_percent = 100;    /* 最高速 */
            break;
        default:
            return 1;
    }
    
    return FAN_SetSpeed(speed_percent);
}

/**
  * @brief  获取风扇当前速度百分比
  * @param  无
  * @retval 速度百分比 (0-100%)
  */
uint8_t FAN_GetSpeed(void)
{
    return fan_status.speed_percent;
}

/**
  * @brief  获取风扇状态
  * @param  status: 状态结构体指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_GetStatus(FAN_Status_t *status)
{
    if (status == NULL) {
        return 1;
    }
    
    memcpy(status, &fan_status, sizeof(FAN_Status_t));
    return 0;
}

/**
  * @brief  启动风扇 (以当前设置的速度)
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Start(void)
{
    /* 如果当前速度为0，则以最低速启动 */
    if (fan_status.speed_percent == 0) {
        FAN_SetSpeed(FAN_START_SPEED_PERCENT);
    } else {
        fan_status.is_running = 1;
    }
    
    return 0;
}

/**
  * @brief  停止风扇
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Stop(void)
{
    FAN_SetSpeed(0);
    return 0;
}

/**
  * @brief  设置自动模式的温度阈值
  * @param  trigger_temp: 触发温度 (°C)
  * @param  stop_temp: 停止温度 (°C)
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetAutoThreshold(float trigger_temp, float stop_temp)
{
    if (trigger_temp <= stop_temp) {
        return 1;  /* 触发温度必须高于停止温度 */
    }
    
    fan_status.trigger_temp = trigger_temp;
    fan_status.stop_temp = stop_temp;
    
    return 0;
}

/**
  * @brief  自动模式：根据温度调节风扇速度
  * @param  temperature: 当前温度 (°C)
  * @retval 0: 成功, 1: 失败
  *
  * 温度控制曲线：
  *   T < stop_temp:      风扇停止 (0%)
  *   T = stop_temp:      风扇停止 (0%)
  *   stop_temp < T < trigger_temp: 速度从0递增到100
  *   T >= trigger_temp:  风扇最高速 (100%)
  */
uint8_t FAN_AutoControl(float temperature)
{
    uint8_t new_speed = 0;
    
    if (temperature < fan_status.stop_temp) {
        /* 温度过低，停止风扇 */
        new_speed = 0;
    } else if (temperature >= fan_status.trigger_temp) {
        /* 温度过高，全速运行 */
        new_speed = 100;
    } else {
        /* 温度在范围内，线性计算风扇速度 */
        float temp_range = fan_status.trigger_temp - fan_status.stop_temp;
        float temp_delta = temperature - fan_status.stop_temp;
        new_speed = (uint8_t)((temp_delta / temp_range) * 100);
        
        /* 确保速度不低于最小值 */
        if (new_speed > 0 && new_speed < FAN_MIN_SPEED_PERCENT) {
            new_speed = FAN_MIN_SPEED_PERCENT;
        }
    }
    
    return FAN_SetSpeed(new_speed);
}

/**
  * @brief  设置工作模式
  * @param  mode: 工作模式
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetMode(FAN_Mode_t mode)
{
    fan_status.mode = mode;
    
    /* 如果切换到 OFF 模式，停止风扇 */
    if (mode == FAN_MODE_OFF) {
        FAN_Stop();
    }
    
    return 0;
}

/**
  * @brief  获取工作模式
  * @param  无
  * @retval 当前工作模式
  */
FAN_Mode_t FAN_GetMode(void)
{
    return fan_status.mode;
}

/**
  * @brief  PWM 模拟实现 (基于GPIO的软件PWM)
  * @param  每 1ms 调用一次（由SysTick中断或定时器调用）
  * @retval 无
  *
  * 此函数实现了基于GPIO的软件PWM：
  *   - 周期为 FAN_PWM_PERIOD (1ms)
  *   - 脉冲宽度由 pwm_pulse_width 设定
  *   - 输出到 Fan_CTRL_GPIO_Port / Fan_CTRL_Pin
  */
void FAN_PWM_Process(void)
{
    /* 仅在风扇运行时生成PWM信号 */
    if (fan_status.is_running == 0) {
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
        pwm_counter = 0;
        return;
    }
    
    /* 计数器递增 */
    if (pwm_counter < FAN_PWM_PERIOD) {
        /* 在脉冲宽度内，输出高电平 */
        if (pwm_counter < pwm_pulse_width) {
            HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_SET);
        } else {
            /* 脉冲宽度外，输出低电平 */
            HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
        }
        pwm_counter++;
    } else {
        /* 周期完成，重新开始 */
        pwm_counter = 0;
    }
}

/**
  * @brief  PWM 处理函数的简化版本 (使用定时器中断实现)
  * @param  应该在 1ms 定时器中断中调用
  * @retval 无
  *
  * 更高效的实现方式（用于10ms或更长周期的中断）
  */
void FAN_PWM_ProcessFast(void)
{
    static uint8_t pwm_cycle = 0;
    
    if (fan_status.is_running == 0) {
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
        return;
    }
    
    /* 每10ms调用一次时，将周期分为10段 */
    if (pwm_cycle < (fan_status.speed_percent / 10)) {
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
    }
    
    pwm_cycle++;
    if (pwm_cycle >= 10) {
        pwm_cycle = 0;
    }
}

/**
  * @brief  模拟PWM（直接设置GPIO电平）
  * @param  无
  * @retval 无
  *
  * 简单的PWM实现，直接操作GPIO
  * 用于不支持硬件PWM的情况
  */
void FAN_ControlDirect(uint8_t speed_percent)
{
    FAN_SetSpeed(speed_percent);
    
    /* 直接控制GPIO实现简单的速度调节 */
    if (speed_percent == 0) {
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_RESET);
    } else if (speed_percent >= 50) {
        /* 大于等于50%，认为是全速 */
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_SET);
    } else {
        /* 小于50%，使用PWM模拟 */
        HAL_GPIO_WritePin(Fan_CTRL_GPIO_Port, Fan_CTRL_Pin, GPIO_PIN_SET);
    }
}
