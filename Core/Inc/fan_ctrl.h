#ifndef __FAN_CTRL_H__
#define __FAN_CTRL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* 风扇工作模式 */
typedef enum {
    FAN_MODE_OFF = 0,           /* 风扇关闭 */
    FAN_MODE_MANUAL = 1,        /* 手动模式 - 设置固定速度 */
    FAN_MODE_AUTO = 2           /* 自动模式 - 根据温度自动调节 */
} FAN_Mode_t;

/* 风扇速度等级 */
typedef enum {
    FAN_SPEED_LEVEL_0 = 0,      /* 停止 (0%) */
    FAN_SPEED_LEVEL_1 = 1,      /* 最低速 (25%) */
    FAN_SPEED_LEVEL_2 = 2,      /* 低速 (50%) */
    FAN_SPEED_LEVEL_3 = 3,      /* 中速 (75%) */
    FAN_SPEED_LEVEL_4 = 4       /* 最高速 (100%) */
} FAN_SpeedLevel_t;

/* 风扇状态结构体 */
typedef struct {
    FAN_Mode_t mode;            /* 工作模式 */
    uint8_t speed_percent;      /* 速度百分比 (0-100%) */
    uint16_t rpm;               /* 转速 (RPM) */
    uint8_t is_running;         /* 是否运行 */
    float trigger_temp;         /* 触发温度 */
    float stop_temp;            /* 停止温度 */
} FAN_Status_t;

/* PWM 配置常数 */
#define FAN_PWM_PERIOD          1000    /* PWM周期 (1ms) */
#define FAN_MIN_SPEED_PERCENT   20      /* 最小速度百分比 (防止堵转) */
#define FAN_START_SPEED_PERCENT 50      /* 启动速度百分比 */

/* 函数声明 */

/**
  * @brief  初始化风扇驱动 (GPIO方式)
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Init(void);

/**
  * @brief  初始化风扇驱动 (PWM方式 - 如果有定时器)
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Init_PWM(void);

/**
  * @brief  设置风扇速度 (百分比 0-100%)
  * @param  speed_percent: 速度百分比
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetSpeed(uint8_t speed_percent);

/**
  * @brief  设置风扇速度等级
  * @param  level: 速度等级 (0-4)
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetSpeedLevel(FAN_SpeedLevel_t level);

/**
  * @brief  获取风扇当前速度百分比
  * @param  无
  * @retval 速度百分比 (0-100%)
  */
uint8_t FAN_GetSpeed(void);

/**
  * @brief  获取风扇状态
  * @param  status: 状态结构体指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_GetStatus(FAN_Status_t *status);

/**
  * @brief  启动风扇
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Start(void);

/**
  * @brief  停止风扇
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_Stop(void);

/**
  * @brief  设置自动模式的温度阈值
  * @param  trigger_temp: 触发温度 (°C)
  * @param  stop_temp: 停止温度 (°C)
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetAutoThreshold(float trigger_temp, float stop_temp);

/**
  * @brief  自动模式：根据温度调节风扇速度
  * @param  temperature: 当前温度 (°C)
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_AutoControl(float temperature);

/**
  * @brief  设置工作模式
  * @param  mode: 工作模式
  * @retval 0: 成功, 1: 失败
  */
uint8_t FAN_SetMode(FAN_Mode_t mode);

/**
  * @brief  获取工作模式
  * @param  无
  * @retval 当前工作模式
  */
FAN_Mode_t FAN_GetMode(void);

/**
  * @brief  PWM 模拟实现 (基于GPIO的软件PWM)
  * @param  周期内调用，用于生成PWM波形
  * @retval 无
  */
void FAN_PWM_Process(void);

#ifdef __cplusplus
}
#endif

#endif /* __FAN_CTRL_H__ */
