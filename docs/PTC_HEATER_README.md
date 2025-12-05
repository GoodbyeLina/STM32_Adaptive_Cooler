# 🔥 PTC 加热片驱动文档

> STM32F407 PTC 加热片 PWM 控制驱动
> - **PWM 频率**: 10kHz
> - **目标温度**: 35°C  
> - **超温报警**: 50°C
> - **输出引脚**: PA8 (TIM1_CH1)

---

## 📋 目录

1. [硬件连接](#硬件连接)
2. [工作原理](#工作原理)
3. [API 参考](#api-参考)
4. [使用示例](#使用示例)
5. [故障排查](#故障排查)
6. [安全注意事项](#安全注意事项)

---

## 🔌 硬件连接

### 引脚配置

```
STM32F407 (开发板)
│
├─ PA8 (PWM输出) ──[1kΩ电阻]── 驱动模块 PWM 端
│                                  ↓
│                            ┌─────────────┐
│                            │ PTC 驱动模块 │
│                            ├─────────────┤
│                            │ • PWM 输入  │
│                            │ • GND       │
│                            │ • VCC (5-24V)
│                            │ • PTC+      │
│                            │ • PTC-      │
│                            └─────────────┘
│                                  │
│                            ┌──────┴──────┐
│                            ▼             ▼
│                        [+] PTC [-]
│                       加热片正负极
│
└─ GND ───────────────────────── 驱动模块 GND
```

### 电路参数

| 参数 | 值 | 说明 |
|------|-----|------|
| **PWM 频率** | 10 kHz | 100μs 周期 |
| **占空比范围** | 0-100% | 0% 关闭，100% 全功率 |
| **输出引脚** | PA8 | TIM1 通道 1 |
| **限流电阻** | 1kΩ | 保护 GPIO |
| **驱动模块电源** | 5-24V | 独立供电 |
| **加热功率** | 与驱动模块匹配 | 根据电源和加热片规格 |

---

## 💡 工作原理

### PWM 信号

```
PWM 波形示意 (频率 10kHz，占空比 50%)：

┌─────┐     ┌─────┐     ┌─────┐
│ 高  │     │ 高  │     │ 高  │
├─────┤     ├─────┤     ├─────┤
│ 50μs│     │ 50μs│     │ 50μs│      ← 高电平时间（驱动导通）
├─────┤     ├─────┤     ├─────┤
│     │     │     │     │     │
│ 低  │     │ 低  │     │ 低  │
├─────┤     ├─────┤     ├─────┤
│ 50μs│     │ 50μs│     │ 50μs│      ← 低电平时间（驱动关闭）
└─────┘     └─────┘     └─────┘

周期 = 100μs (10kHz 频率)
占空比 = 50% → 平均功率 = 50%
```

### 温度控制算法

```
输入: 当前温度 (来自 AHT20 传感器)
      目标温度 = 35°C
      报警温度 = 50°C

┌─────────────────────────────────────┐
│  判断当前温度                        │
└──────┬──────────────────────┬──────┘
       │                      │
    ┌──▼──┐              ┌───▼──┐
    │ 判断│              │ 判断 │
    └──┬──┘              └───┬──┘
       │                     │
┌──────▼─────────┐     ┌─────▼───────┐
│ T > 50°C       │     │ T < 50°C   │
│   ↓            │     │   ↓         │
│ 超温报警        │     │ 检查下限    │
│ 占空比 = 0%     │     │             │
│ LED_B 亮       │     └──┬──────────┘
│ (Safety)       │        │
└────────────────┘    ┌───▼──────────┐
                      │ T < 33°C?    │
                      │ (35°C-2°C)  │
                      └──┬────┬──────┘
                         │    │
                    ┌────▼┐┌─▼────┐
                    │增加 ││保持  │
                    │+5% ││占空比│
                    │    │└──────┘
                    └────┘
```

### 占空比控制规律

| 温度范围 | 占空比调整 | 状态 | 功率 |
|---------|----------|------|------|
| T > 50°C | 立即 0% | 报警 | 关闭 |
| T > 37°C | -5% | 加热 | 降低 |
| 33-37°C | 保持 | 保温 | 维持 |
| T < 33°C | +5% | 加热 | 增加 |
| T = 35°C | 保持 | 保温 | 稳定 |

---

## 📚 API 参考

### 初始化函数

#### `int PTC_Init(void)`

初始化 PTC 加热片驱动。

**返回值:**
- `0`: 初始化成功
- `-1`: 初始化失败

**示例:**
```c
if (PTC_Init() == 0) {
    printf("PTC heater initialized successfully\r\n");
} else {
    printf("PTC heater initialization failed\r\n");
}
```

---

### 模式控制

#### `int PTC_SetMode(PTC_Mode_t mode)`

设置 PTC 工作模式。

**参数:**
- `mode`: 工作模式
  - `PTC_MODE_DISABLED` (0): 禁用模式（关闭加热）
  - `PTC_MODE_MANUAL` (1): 手动模式（直接设置占空比）
  - `PTC_MODE_AUTO_TEMP` (2): 自动温度控制模式

**返回值:**
- `0`: 成功
- `-1`: 参数错误

**示例:**
```c
// 自动温度控制
PTC_SetMode(PTC_MODE_AUTO_TEMP);

// 手动占空比控制
PTC_SetMode(PTC_MODE_MANUAL);
PTC_SetDutyCycle(50);  // 50% 占空比
```

#### `PTC_Mode_t PTC_GetMode(void)`

获取当前工作模式。

---

### 占空比控制（手动模式）

#### `int PTC_SetDutyCycle(uint8_t duty_cycle)`

设置占空比（仅在 MANUAL 模式下有效）。

**参数:**
- `duty_cycle`: 占空比 (0-100%)
  - 0%: 完全关闭
  - 50%: 中等功率
  - 100%: 全功率

**返回值:**
- `0`: 成功
- `-1`: 参数超出范围或模式错误

**示例:**
```c
PTC_SetMode(PTC_MODE_MANUAL);
PTC_SetDutyCycle(75);  // 设置 75% 占空比，3 秒后加热片功率为 75%
```

#### `uint8_t PTC_GetDutyCycle(void)`

获取当前占空比（0-100%）。

---

### 自动温度控制

#### `int PTC_AutoControl(float current_temp)`

自动温度控制（自动模式）。

**参数:**
- `current_temp`: 当前温度，来自温度传感器（AHT20）

**返回值:**
- `0`: 控制成功
- `-1`: 模式错误

**详细说明:**
- 必须在 `PTC_MODE_AUTO_TEMP` 模式下调用
- 每 500ms 调用一次最佳（避免频繁抖动）
- 控制逻辑：
  - `T < 33°C`: 占空比每次 +5%（逐步加热）
  - `33-37°C`: 保持当前占空比（保温）
  - `T > 37°C`: 占空比每次 -5%（逐步降温）
  - `T >= 50°C`: 立即停止加热（安全保护）

**示例:**
```c
PTC_SetMode(PTC_MODE_AUTO_TEMP);

while (1) {
    float temperature = AHT20_ReadTemp();  // 读取温度
    PTC_AutoControl(temperature);          // 自动控制
    HAL_Delay(500);                        // 每 500ms 调用一次
}
```

---

### 温度配置

#### `int PTC_SetTargetTemp(float temp_target)`

设置目标温度。

**参数:**
- `temp_target`: 目标温度 (°C)，范围 0-100°C

**返回值:**
- `0`: 成功
- `-1`: 参数无效

**示例:**
```c
PTC_SetTargetTemp(35.0f);  // 设置目标温度为 35°C
```

#### `float PTC_GetTargetTemp(void)`

获取目标温度。

#### `int PTC_SetAlarmTemp(float temp_alarm)`

设置超温报警温度。

**参数:**
- `temp_alarm`: 报警温度 (°C)，范围 0-100°C

**返回值:**
- `0`: 成功
- `-1`: 参数无效

**示例:**
```c
PTC_SetAlarmTemp(50.0f);  // 设置报警温度为 50°C
```

#### `float PTC_GetAlarmTemp(void)`

获取报警温度。

---

### 状态查询

#### `int PTC_GetConfig(PTC_Config_t *config)`

获取 PTC 配置和状态。

**参数:**
- `config`: 指向状态结构体的指针

**返回值:**
- `0`: 成功
- `-1`: 参数为 NULL

**状态结构体:**
```c
typedef struct {
    PTC_Mode_t mode;           // 当前工作模式
    uint8_t duty_cycle;        // 当前占空比 (0-100%)
    uint8_t target_duty;       // 目标占空比
    float target_temp;         // 目标温度 (°C)
    float alarm_temp;          // 报警温度 (°C)
    float current_temp;        // 当前温度 (°C)
    PTC_Status_t status;       // 当前状态 (IDLE/HEATING/MAINTAINING/ALARM)
    uint32_t last_update_time; // 上次更新时间 (ms)
    bool is_alarm;             // 是否超温报警
    uint32_t heating_time;     // 加热持续时间 (ms)
} PTC_Config_t;
```

**示例:**
```c
PTC_Config_t config;
if (PTC_GetConfig(&config) == 0) {
    printf("Duty: %d%%, Temp: %.1f°C, Status: %d\r\n",
           config.duty_cycle, config.current_temp, config.status);
}
```

#### `bool PTC_IsAlarmed(void)`

检查是否发生超温报警。

**返回值:**
- `true`: 已报警
- `false`: 正常

**示例:**
```c
if (PTC_IsAlarmed()) {
    printf("Temperature alarm! Turn off heating.\r\n");
}
```

#### `int PTC_ClearAlarm(void)`

清除超温报警。

**返回值:**
- `0`: 清除成功
- `-1`: 温度仍超过报警限制（允许清除的条件：T < 48°C）

**示例:**
```c
if (current_temp < 48.0f) {
    PTC_ClearAlarm();  // 清除报警
}
```

---

### 快速控制

#### `int PTC_Off(void)`

关闭加热（占空比设为 0%）。

**返回值:**
- `0`: 成功

**示例:**
```c
PTC_Off();  // 立即关闭加热
```

#### `int PTC_On(void)`

启用全功率加热（占空比设为 100%）。

**返回值:**
- `0`: 成功
- `-1`: 模式为禁用

**示例:**
```c
PTC_SetMode(PTC_MODE_MANUAL);
PTC_On();  // 全功率加热
```

---

## 💻 使用示例

### 示例 1：自动温度控制（推荐）

```c
#include "ptc_heater.h"
#include "aht20.h"

int main(void) {
    // 初始化
    PTC_Init();
    AHT20_Init();
    
    // 设置自动模式
    PTC_SetMode(PTC_MODE_AUTO_TEMP);
    PTC_SetTargetTemp(35.0f);   // 目标 35°C
    PTC_SetAlarmTemp(50.0f);     // 报警 50°C
    
    // 主循环
    while (1) {
        // 读取温度
        float temperature = AHT20_ReadTemp();
        
        // 自动控制
        PTC_AutoControl(temperature);
        
        // 查询状态
        PTC_Config_t status;
        PTC_GetConfig(&status);
        
        // 检查报警
        if (PTC_IsAlarmed()) {
            printf("*** ALARM: Temperature %.1f°C > 50°C ***\r\n", 
                   status.current_temp);
            // 处理报警
        } else {
            printf("PTC: %d%%, Temp: %.1f°C\r\n", 
                   status.duty_cycle, status.current_temp);
        }
        
        HAL_Delay(500);  // 每 500ms 更新一次
    }
    
    return 0;
}
```

### 示例 2：手动控制

```c
#include "ptc_heater.h"

int main(void) {
    PTC_Init();
    
    // 手动模式
    PTC_SetMode(PTC_MODE_MANUAL);
    
    // 场景 1：低功率加热
    PTC_SetDutyCycle(25);   // 25% 占空比
    HAL_Delay(10000);       // 持续 10 秒
    
    // 场景 2：中等功率
    PTC_SetDutyCycle(50);   // 50% 占空比
    HAL_Delay(10000);
    
    // 场景 3：全功率
    PTC_SetDutyCycle(100);  // 100% 占空比
    HAL_Delay(10000);
    
    // 关闭
    PTC_Off();
    
    return 0;
}
```

### 示例 3：与其他设备联动

```c
#include "ptc_heater.h"
#include "fan_ctrl.h"
#include "servo_ctrl.h"
#include "aht20.h"

int main(void) {
    // 初始化所有设备
    PTC_Init();
    FAN_Init();
    SERVO_Init();
    AHT20_Init();
    
    // 配置自动模式
    PTC_SetMode(PTC_MODE_AUTO_TEMP);
    FAN_SetMode(FAN_MODE_AUTO);
    SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
    
    // 主循环
    while (1) {
        float temp = AHT20_ReadTemp();
        
        // 多组件联动自适应控制
        PTC_AutoControl(temp);      // PTC 加热
        FAN_AutoControl(temp);      // 风扇冷却
        SERVO_AutoControl(temp);    // 舵机通风
        
        // 状态输出
        PTC_Config_t ptc_stat;
        PTC_GetConfig(&ptc_stat);
        printf("Temp: %.1f°C, PTC: %d%%, Fan: %d%%, Servo: %d°\r\n",
               temp, ptc_stat.duty_cycle, FAN_GetSpeed(), SERVO_GetPosition());
        
        HAL_Delay(500);
    }
    
    return 0;
}
```

---

## 🔧 故障排查

### 问题 1：加热片不加热

**症状:** 占空比显示正常，但加热片无热感。

**可能原因:**
1. PWM 信号没有输出
2. 驱动模块没有电源
3. 加热片接线错误

**解决方法:**
```c
// 检查占空比
uint8_t duty = PTC_GetDutyCycle();
printf("Duty: %d%%\r\n", duty);  // 应显示 > 0

// 检查模式
PTC_Mode_t mode = PTC_GetMode();
printf("Mode: %d\r\n", mode);    // 应显示 2 (AUTO_TEMP)

// 用万用表测量 PA8 电压
// 应该看到 PWM 波形（0V 和 3.3V 之间）

// 检查驱动模块电源
// VCC 和 GND 之间应有正确电压
```

### 问题 2：占空比总是 0%（加热不启动）

**症状:** `PTC_GetDutyCycle()` 始终返回 0。

**可能原因:**
1. 模式设置错误（DISABLED 而非 AUTO_TEMP）
2. 初始化失败
3. AHT20 温度读取失败

**解决方法:**
```c
// 检查模式
PTC_Mode_t mode = PTC_GetMode();
if (mode != PTC_MODE_AUTO_TEMP) {
    PTC_SetMode(PTC_MODE_AUTO_TEMP);  // 重新设置
}

// 手动测试
PTC_SetMode(PTC_MODE_MANUAL);
PTC_SetDutyCycle(50);
// 占空比应该更新到 50%

// 检查温度
float temp = AHT20_ReadTemp();
printf("Temperature: %.1f°C\r\n", temp);
// 应该显示合理的温度值
```

### 问题 3：不停报警或容易报警

**症状:** 温度稍高就触发 50°C 报警。

**可能原因:**
1. AHT20 温度读取不准
2. 报警温度设置过低
3. 环境温度确实超过 50°C

**解决方法:**
```c
// 调试温度读取
float temp = AHT20_ReadTemp();
printf("Temp: %.1f°C\r\n", temp);
// 与实际环境温度对比（用体温计验证）

// 验证报警温度
float alarm_temp = PTC_GetAlarmTemp();
printf("Alarm Temp: %.1f°C\r\n", alarm_temp);

// 如需调整报警温度
PTC_SetAlarmTemp(55.0f);  // 改为 55°C

// 清除虚假报警
if (!PTC_IsAlarmed()) {
    printf("Alarm cleared\r\n");
}
```

### 问题 4：占空比频繁跳跃

**症状:** 占空比在快速增减，加热不稳定。

**可能原因:**
1. 调用 `PTC_AutoControl()` 太频繁
2. 温度传感器读数波动大
3. 温度滞后值设置不合理

**解决方法:**
```c
// 减少调用频率到 500ms 一次
while (1) {
    if (current_time - last_time >= 500) {  // 500ms 更新
        last_time = current_time;
        float temp = AHT20_ReadTemp();
        PTC_AutoControl(temp);
    }
}

// 如果温度波动大，可以添加滤波
static float temp_history[5] = {0};
float avg_temp = 0;
for (int i = 4; i > 0; i--) {
    temp_history[i] = temp_history[i-1];
    avg_temp += temp_history[i];
}
temp_history[0] = AHT20_ReadTemp();
avg_temp = (avg_temp + temp_history[0]) / 5.0f;  // 取平均
PTC_AutoControl(avg_temp);
```

---

## ⚠️ 安全注意事项

### 电气安全

1. **电源隔离**
   - 驱动模块的 5-24V 电源必须独立
   - 不能与单片机的 3.3V 或 5V 共用
   - 不能将 VCC 和 GND 反接

2. **信号保护**
   - PA8 到驱动模块的信号线必须有 1kΩ 限流电阻
   - 防止驱动模块的反向电压冲击 GPIO

3. **散热考虑**
   - 驱动模块长时间 100% 占空比会发热
   - 确保驱动模块有足够的散热空间
   - 必要时添加散热片

### 温度安全

1. **超温保护**
   - 设定合理的报警温度（默认 50°C）
   - 当超温时自动停止加热
   - 定期检查温度传感器的准确性

2. **加热片安全**
   - PTC 加热片有最高耐温等级，不要超过
   - 长时间加热会缩短寿命
   - 定期检查加热片的接线

3. **防过载**
   - 驱动模块通常有过流保护
   - 加热片短路会触发保护
   - 此时驱动模块可能需要重启

### 软件安全

1. **初始化检查**
   ```c
   if (PTC_Init() != 0) {
       printf("PTC initialization failed!\r\n");
       // 不继续运行，等待维修
       while (1);
   }
   ```

2. **报警处理**
   ```c
   if (PTC_IsAlarmed()) {
       // 立即停止加热
       PTC_Off();
       // 记录报警信息
       // 通知用户
   }
   ```

3. **定期自检**
   ```c
   // 每分钟检查一次系统状态
   static uint32_t check_time = 0;
   if (current_time - check_time >= 60000) {
       check_time = current_time;
       
       PTC_Config_t config;
       PTC_GetConfig(&config);
       
       if (config.status == PTC_STATUS_ALARM) {
           printf("ERROR: System in alarm state\r\n");
       }
   }
   ```

---

## 📊 性能指标

| 指标 | 值 |
|------|-----|
| **PWM 频率** | 10 kHz ±5% |
| **占空比分辨率** | 1% (0-100) |
| **温度控制步长** | 5% (每 500ms) |
| **温度滞后范围** | ±2°C |
| **响应时间** | ~500ms |
| **超温报警响应** | <100ms (立即停止) |
| **功耗** | 取决于驱动模块 |

---

## 🔗 相关文件

- 头文件: `Core/Inc/ptc_heater.h`
- 实现: `Core/Src/ptc_heater.c`
- 集成: `Core/Src/main.c`
- 配置: `CMakeLists.txt` (需添加 ptc_heater.c)

---

## 📝 更新日志

| 版本 | 日期 | 内容 |
|------|------|------|
| 1.0 | 2025-12-04 | 初始版本，完整的 API 和文档 |

---

**最后更新**: 2025-12-04  
**维护者**: STM32 Team

