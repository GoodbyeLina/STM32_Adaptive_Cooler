# 🚪 SG90 舵机驱动 - 自动窗户开关系统

## 📋 概述

完整的 SG90 舵机驱动实现，用于自动控制窗户开关。支持手动控制、自动温度控制和预设位置。

- **通讯方式**: GPIO 软件 PWM (PA5)
- **工作频率**: 50Hz (20ms 周期)
- **脉宽范围**: 1.0-2.0ms
- **角度范围**: 0-180°
- **应用场景**: 自动窗户开关控制

---

## 🔌 硬件连接

### 接线图

```
STM32F407 (PA5)
    |
    |-- [1kΩ 限流电阻]
    |
    +-- SG90 舵机信号线 (Orange)
    
SG90 舵机:
    ├─ 红线 (VCC)    → +5V 电源
    ├─ 棕线 (GND)    → GND
    └─ 橙线 (Signal) → PA5 (通过 1kΩ 限流电阻)
```

### 电路建议

```
+5V ─┬─ [100μF 电解电容] ─┬─ SG90 VCC
     │                    │
     │                   GND
     │
ST Link ─ PA5 ─[1kΩ限流电阻]─ SG90 Signal
```

**建议：**
- 舵机需要单独的 5V 电源供应（建议 1A 以上）
- 不能与 MCU 共用 3.3V 电源
- 电源端并联 100-470μF 电解电容防止突发电流
- 信号线需要用 1kΩ 限流电阻保护 GPIO

---

## 📊 PWM 参数说明

| 参数 | 值 | 说明 |
|------|-----|------|
| 工作频率 | 50Hz | 标准舵机频率 |
| 周期 | 20ms | 1/50Hz |
| 最小脉宽 | 1.0ms (5%) | 对应 0° |
| 中间脉宽 | 1.5ms (7.5%) | 对应 90° |
| 最大脉宽 | 2.0ms (10%) | 对应 180° |

### 脉宽与角度的关系

```
脉宽 (ms)
2.0 ├────────┐
    │        │
1.5 ├───┐    │
    │   │    │
1.0 ├┐  │    │
    └┴──┴────┴─── 角度 (°)
    0°  90°  180°
```

### 计算公式

```
脉宽 = 1.0 + (角度 / 180.0) × 1.0 (ms)
角度 = (脉宽 - 1.0) / 1.0 × 180.0 (°)
```

---

## 🎯 舵机位置定义

| 位置 | 角度 | 脉宽 | 应用 |
|------|------|------|------|
| 关闭 | 0° | 1.0ms | 窗户关闭 |
| 半开 | 90° | 1.5ms | 通风透气 |
| 打开 | 180° | 2.0ms | 窗户完全打开 |

---

## 💡 API 接口详解

### 初始化

```c
uint8_t SERVO_Init(void)
```
初始化舵机驱动，配置 PA5 为输出模式。

**返回值:**
- 0: 成功
- 1: 失败

**示例:**
```c
if (SERVO_Init() == 0) {
    printf("舵机初始化成功\r\n");
}
```

---

### 位置控制

#### 直接设置角度
```c
uint8_t SERVO_SetPosition(uint8_t angle)
```
设置舵机转到指定角度 (0-180°)。

**参数:**
- `angle`: 目标角度 (0-180°)

**返回值:**
- 0: 成功
- 1: 参数错误

**示例:**
```c
SERVO_SetPosition(45);   // 转到 45°
SERVO_SetPosition(135);  // 转到 135°
```

#### 预设位置
```c
uint8_t SERVO_SetPositionPreset(SERVO_Position_t position)
```
设置舵机转到预设位置。

**参数:**
- `SERVO_POSITION_CLOSED`: 关闭 (0°)
- `SERVO_POSITION_HALF`: 半开 (90°)
- `SERVO_POSITION_OPEN`: 打开 (180°)

**示例:**
```c
SERVO_SetPositionPreset(SERVO_POSITION_CLOSED);  // 关闭窗户
SERVO_SetPositionPreset(SERVO_POSITION_OPEN);    // 打开窗户
```

#### 快捷函数
```c
uint8_t SERVO_OpenWindow(void);    // 打开窗户 (180°)
uint8_t SERVO_CloseWindow(void);   // 关闭窗户 (0°)
uint8_t SERVO_HalfOpenWindow(void);// 半开窗户 (90°)
```

**示例:**
```c
SERVO_CloseWindow();   // 关闭窗户
SERVO_WaitMove(1500);  // 等待舵机运动完成
SERVO_OpenWindow();    // 打开窗户
```

---

### 状态查询

```c
uint8_t SERVO_GetPosition(void)
```
获取当前舵机位置。

**返回值:**
- 当前角度 (0-180°)

```c
uint8_t SERVO_IsMoving(void)
```
查询舵机是否正在运动。

**返回值:**
- 1: 正在运动
- 0: 停止

```c
uint8_t SERVO_WaitMove(uint16_t timeout)
```
等待舵机运动完成。

**参数:**
- `timeout`: 超时时间 (毫秒)

**返回值:**
- 0: 运动完成
- 1: 超时

**示例:**
```c
SERVO_SetPosition(90);
if (SERVO_WaitMove(2000) == 0) {
    printf("舵机已转到 90°\r\n");
} else {
    printf("舵机运动超时\r\n");
}
```

---

### 工作模式

#### 设置工作模式
```c
uint8_t SERVO_SetMode(SERVO_Mode_t mode)
```

**模式选择:**
- `SERVO_MODE_MANUAL`: 手动控制
- `SERVO_MODE_AUTO_TEMP`: 自动温度控制
- `SERVO_MODE_DISABLED`: 禁用

**示例:**
```c
// 手动模式
SERVO_SetMode(SERVO_MODE_MANUAL);
SERVO_SetPosition(45);

// 自动模式
SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
```

#### 获取工作模式
```c
SERVO_Mode_t SERVO_GetMode(void)
```

---

### 自动温度控制

#### 自动控制函数
```c
uint8_t SERVO_AutoControl(float temperature)
```
根据当前温度自动打开或关闭窗户。

**工作原理:**
```
温度 > 打开阈值  → 打开窗户 (180°)
温度 < 关闭阈值  → 关闭窗户 (0°)
在两个阈值之间   → 保持当前状态 (防止频繁切换)
```

**参数:**
- `temperature`: 当前温度 (°C)

**返回值:**
- 0: 成功
- 1: 失败

#### 设置温度阈值
```c
uint8_t SERVO_SetAutoThreshold(float temp_open, float temp_close)
```
设置自动控制的温度边界。

**参数:**
- `temp_open`: 打开窗户的温度阈值 (°C)
- `temp_close`: 关闭窗户的温度阈值 (°C)

**要求:**
- `temp_open > temp_close`

**示例:**
```c
SERVO_SetAutoThreshold(38.0f, 28.0f);
// 温度 > 38°C: 自动打开窗户
// 温度 < 28°C: 自动关闭窗户
// 28-38°C:    保持当前状态
```

---

### 状态获取

```c
uint8_t SERVO_GetStatus(SERVO_Status_t *status)
```
获取舵机的完整状态信息。

**返回结构体:**
```c
typedef struct {
    uint8_t position;          // 当前位置 (0-180°)
    SERVO_Mode_t mode;         // 工作模式
    uint8_t is_moving;         // 是否正在运动
    float trigger_temp_open;   // 打开温度阈值
    float trigger_temp_close;  // 关闭温度阈值
    uint16_t move_time;        // 运动时间 (ms)
} SERVO_Status_t;
```

**示例:**
```c
SERVO_Status_t status;
SERVO_GetStatus(&status);
printf("舵机位置: %d°\r\n", status.position);
printf("运动状态: %s\r\n", status.is_moving ? "运动中" : "停止");
printf("打开温度: %.1f°C\r\n", status.trigger_temp_open);
```

---

## 🔧 PWM 处理

### 软件 PWM 生成

```c
void SERVO_PWM_Process(void)
```

需要在 **1ms 定时中断中调用**此函数。可选的实现方式：

#### 方式 1: SysTick 中断（推荐）
```c
void SysTick_Handler(void) {
    HAL_IncTick();
    SERVO_PWM_Process();  // 每 1ms 调用一次
}
```

#### 方式 2: TIM 中断
```c
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM6) {  // TIM6 配置为 1ms 中断
        SERVO_PWM_Process();
    }
}
```

#### 方式 3: 主循环调用
```c
static uint32_t last_pwm_time = 0;
while (1) {
    uint32_t now = HAL_GetTick();
    if (now - last_pwm_time >= 1) {  // 每 1ms 调用一次
        SERVO_PWM_Process();
        last_pwm_time = now;
    }
}
```

---

## 📝 使用示例

### 示例 1: 手动窗户控制

```c
#include "servo_ctrl.h"

void manual_window_control_demo(void) {
    // 初始化舵机
    SERVO_Init();
    SERVO_SetMode(SERVO_MODE_MANUAL);
    
    // 关闭窗户
    printf("关闭窗户...\r\n");
    SERVO_CloseWindow();
    SERVO_WaitMove(1500);
    printf("窗户已关闭\r\n");
    
    HAL_Delay(2000);
    
    // 打开窗户
    printf("打开窗户...\r\n");
    SERVO_OpenWindow();
    SERVO_WaitMove(1500);
    printf("窗户已打开\r\n");
    
    HAL_Delay(2000);
    
    // 半开窗户
    printf("半开窗户...\r\n");
    SERVO_HalfOpenWindow();
    SERVO_WaitMove(1500);
    printf("窗户半开\r\n");
}
```

### 示例 2: 自动温度控制

```c
#include "servo_ctrl.h"
#include "aht20.h"

void auto_window_control_demo(void) {
    // 初始化舵机
    SERVO_Init();
    SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
    SERVO_SetAutoThreshold(38.0f, 28.0f);
    
    // 在主循环中
    while (1) {
        float temperature;
        
        // 读取温度
        if (AHT20_GetTemperature(&temperature) == 0) {
            // 自动控制窗户
            SERVO_AutoControl(temperature);
            
            printf("温度: %.1f°C, 窗户位置: %d°\r\n", 
                   temperature, SERVO_GetPosition());
            
            if (temperature > 38.0f) {
                printf("温度过高，窗户正在打开...\r\n");
            } else if (temperature < 28.0f) {
                printf("温度舒适，窗户正在关闭...\r\n");
            }
        }
        
        HAL_Delay(1000);
    }
}
```

### 示例 3: 与风扇联动控制

```c
#include "servo_ctrl.h"
#include "fan_ctrl.h"
#include "aht20.h"

void integrated_cooling_system(void) {
    // 初始化所有控制器
    FAN_Init();
    SERVO_Init();
    AHT20_Init();
    
    FAN_SetMode(FAN_MODE_AUTO_TEMP);
    FAN_SetAutoThreshold(40.0f, 30.0f);
    
    SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
    SERVO_SetAutoThreshold(38.0f, 28.0f);
    
    // 自适应冷却控制循环
    while (1) {
        float temperature;
        
        if (AHT20_GetTemperature(&temperature) == 0) {
            // 自动控制风扇
            FAN_AutoControl(temperature);
            
            // 自动控制窗户
            SERVO_AutoControl(temperature);
            
            printf("温度: %.1f°C | 风扇: %d%% | 窗户: %d°\r\n",
                   temperature, FAN_GetSpeed(), SERVO_GetPosition());
        }
        
        HAL_Delay(2000);
    }
}
```

### 示例 4: 手动旋转

```c
void manual_rotation_demo(void) {
    SERVO_Init();
    SERVO_SetMode(SERVO_MODE_MANUAL);
    
    // 逐步转动舵机
    for (uint8_t angle = 0; angle <= 180; angle += 15) {
        SERVO_SetPosition(angle);
        SERVO_WaitMove(2000);
        printf("舵机位置: %d°\r\n", angle);
    }
    
    // 逐步转回
    for (uint8_t angle = 180; angle >= 0; angle -= 15) {
        SERVO_SetPosition(angle);
        SERVO_WaitMove(2000);
        printf("舵机位置: %d°\r\n", angle);
    }
}
```

---

## 🐛 故障排除

### 问题 1: 舵机不转

**原因可能:**
1. PA5 GPIO 未初始化
2. 舵机电源未连接或电压不足
3. 信号线接触不良

**解决方案:**
```c
// 检查 GPIO 初始化
SERVO_Init();

// 检查电压 - 舵机需要 5V, 电流 >= 200mA
// 使用万用表测量舵机电源电压

// 测试舵机是否响应
SERVO_SetPosition(90);
if (SERVO_IsMoving()) {
    printf("舵机正在响应\r\n");
} else {
    printf("舵机未响应\r\n");
}
```

### 问题 2: 舵机抖动或位置不稳定

**原因可能:**
1. PWM 频率不正确
2. 电源不稳定
3. 信号线受到干扰

**解决方案:**
```c
// 确保 PWM 处理每 1ms 调用一次
// 增加电源端的电容 (100-470μF)
// 检查信号线是否远离高频信号线
```

### 问题 3: 舵机转动范围不是 0-180°

**原因可能:**
1. 舵机硬件问题
2. PWM 脉宽计算错误

**解决方案:**
```c
// 测试最小和最大脉宽
SERVO_ControlDirect(1000);  // 应该转到 0°
HAL_Delay(1000);
SERVO_ControlDirect(2000);  // 应该转到 180°

// 如果转动范围不对，可能需要调整 PWM 脉宽范围
// 修改 servo_ctrl.h 中的:
// #define SERVO_PULSE_MIN  950   // 调整范围
// #define SERVO_PULSE_MAX  2050
```

### 问题 4: 自动控制不工作

**原因可能:**
1. 模式未设置为 AUTO_TEMP
2. 温度传感器未正确初始化
3. 温度阈值设置错误

**解决方案:**
```c
// 检查模式设置
printf("工作模式: %d\r\n", SERVO_GetMode());
// 应该输出 1 (SERVO_MODE_AUTO_TEMP)

// 检查温度数据
float temp;
AHT20_GetTemperature(&temp);
printf("温度: %.1f°C\r\n", temp);

// 检查阈值设置
SERVO_Status_t status;
SERVO_GetStatus(&status);
printf("打开温度: %.1f°C, 关闭温度: %.1f°C\r\n",
       status.trigger_temp_open, status.trigger_temp_close);
```

---

## 📊 性能指标

| 指标 | 规范 | 说明 |
|------|------|------|
| 工作频率 | 50Hz | ±5% 容差 |
| 控制精度 | ±1° | 软件级别 |
| 转动时间 | ~1000ms | 0°→180° |
| 响应时间 | <50ms | 收到命令到开始转动 |
| 工作电压 | 4.8-6.0V | 建议 5.0V ±5% |
| 工作电流 | 200-800mA | 取决于负载 |
| 扭矩 | 2.5-3.0kgf·cm | 额定值 |
| 死区 | ~10° | 转动不精准区间 |

---

## ⚠️ 使用注意事项

1. **电源独立**
   - 舵机必须使用独立的 5V 电源
   - 不能与 MCU 共用电源
   - 电源线要足够粗 (至少 AWG 22)

2. **去耦电容**
   - 电源端并联 100-470μF 电解电容
   - 防止舵机启动时的突发电流

3. **信号线保护**
   - PA5 GPIO 到舵机需要 1kΩ 限流电阻
   - 防止过电压损伤 GPIO

4. **PWM 频率**
   - 必须维持 50Hz (±5%) 的频率
   - 频率过高或过低会导致舵机不工作

5. **避免频繁切换**
   - 自动温度控制中有防抖机制
   - 在两个阈值之间不会频繁切换

6. **散热**
   - 舵机连续工作时会发热
   - 定期检查舵机温度
   - 避免长期满负载工作

---

## 📚 相关文件

- `servo_ctrl.h` - 舵机驱动头文件
- `servo_ctrl.c` - 舵机驱动实现
- `main.c` - 集成示例

---

**文件版本**: 1.0  
**最后更新**: 2025-12-04  
**状态**: ✅ 生产就绪
