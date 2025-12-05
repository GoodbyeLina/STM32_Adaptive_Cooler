# ⚡ PTC 加热片驱动 - 快速参考

> 5 分钟快速上手指南

---

## 🎯 30 秒快速开始

```c
#include "ptc_heater.h"
#include "aht20.h"

// 初始化
PTC_Init();
PTC_SetMode(PTC_MODE_AUTO_TEMP);    // 自动模式
PTC_SetTargetTemp(35.0f);            // 目标 35°C
PTC_SetAlarmTemp(50.0f);             // 报警 50°C

// 主循环
while (1) {
    float temp = AHT20_ReadTemp();
    PTC_AutoControl(temp);           // 自动控制
    HAL_Delay(500);                  // 每 500ms 更新
}
```

---

## 📊 API 速查表

### 必用函数

| 函数 | 功能 | 返回值 | 用途 |
|------|------|--------|------|
| `PTC_Init()` | 初始化驱动 | 0:成功 | **必须首先调用** |
| `PTC_SetMode(mode)` | 设置工作模式 | 0:成功 | 选择自动或手动 |
| `PTC_AutoControl(temp)` | 自动控制 | 0:成功 | 自动模式下每 500ms 调用 |
| `PTC_SetDutyCycle(duty)` | 设置占空比 | 0:成功 | 手动模式 |
| `PTC_IsAlarmed()` | 检查报警 | true/false | 检查超温 |

### 工作模式

```c
PTC_SetMode(PTC_MODE_DISABLED);   // 禁用 (占空比=0)
PTC_SetMode(PTC_MODE_MANUAL);     // 手动 (直接控制占空比)
PTC_SetMode(PTC_MODE_AUTO_TEMP);  // 自动 (基于温度)
```

### 状态查询

| 函数 | 说明 | 返回值 | 例子 |
|------|------|--------|------|
| `PTC_GetDutyCycle()` | 当前占空比 | 0-100 | `if (PTC_GetDutyCycle() > 80)` |
| `PTC_GetTargetTemp()` | 目标温度 | 浮点数 | `float t = PTC_GetTargetTemp();` |
| `PTC_GetAlarmTemp()` | 报警温度 | 浮点数 | `float a = PTC_GetAlarmTemp();` |
| `PTC_IsAlarmed()` | 是否报警 | true/false | `if (PTC_IsAlarmed())` |
| `PTC_GetConfig(cfg)` | 获取全部状态 | 0:成功 | `PTC_GetConfig(&config);` |

---

## 🔧 常用代码片段

### 1️⃣ 自动温度控制（推荐）

```c
// 初始化（一次）
PTC_Init();
PTC_SetMode(PTC_MODE_AUTO_TEMP);
PTC_SetTargetTemp(35.0f);
PTC_SetAlarmTemp(50.0f);

// 主循环（每 500ms）
while (1) {
    float temp = AHT20_ReadTemp();
    PTC_AutoControl(temp);
    HAL_Delay(500);
}
```

### 2️⃣ 手动占空比控制

```c
// 设置模式
PTC_SetMode(PTC_MODE_MANUAL);

// 设置占空比
PTC_SetDutyCycle(50);   // 50% 功率

// 查询占空比
uint8_t duty = PTC_GetDutyCycle();
printf("Current duty: %d%%\r\n", duty);
```

### 3️⃣ 快速启停

```c
PTC_On();      // 全功率加热 (100%)
HAL_Delay(5000);

PTC_Off();     // 关闭加热 (0%)
```

### 4️⃣ 超温报警处理

```c
if (PTC_IsAlarmed()) {
    printf("ALARM: Temperature too high!\r\n");
    PTC_Off();  // 停止加热
    
    // 等待温度下降
    while (PTC_IsAlarmed()) {
        float temp = AHT20_ReadTemp();
        printf("Temp: %.1f°C\r\n", temp);
        HAL_Delay(1000);
    }
    
    // 清除报警
    PTC_ClearAlarm();
}
```

### 5️⃣ 多设备联动

```c
// 同时控制 PTC、风扇、舵机
while (1) {
    float temp = AHT20_ReadTemp();
    
    // PTC 加热
    PTC_AutoControl(temp);
    
    // 风扇冷却
    FAN_AutoControl(temp);
    
    // 舵机通风
    SERVO_AutoControl(temp);
    
    HAL_Delay(500);
}
```

---

## 🔌 硬件连接快速检查

```
✓ PA8 ──[1kΩ]── PTC 驱动模块 PWM 端
✓ GND ────────── PTC 驱动模块 GND
✓ 驱动模块 VCC (5-24V) 独立电源
✓ 驱动模块 PTC+/- ── 加热片正负极
✓ 加热片无短路，接线牢固
```

---

## 📋 配置参数参考

### 温度参数

| 参数 | 默认值 | 推荐范围 | 说明 |
|------|--------|---------|------|
| 目标温度 | 35°C | 20-45°C | 加热目标温度 |
| 报警温度 | 50°C | 45-80°C | 超温自动关闭 |
| 滞后范围 | ±2°C | ±1-3°C | 防止抖动 |

### PWM 参数

| 参数 | 值 | 说明 |
|------|-----|------|
| 频率 | 10 kHz | 固定值 |
| 周期 | 100 μs | 固定值 |
| 占空比范围 | 0-100% | 可调 |
| 调整步长 | 5% | 每次改变幅度 |
| 更新周期 | 500 ms | 建议周期 |

### 工作模式对比

| 模式 | 控制方式 | 调用频率 | 适用场景 |
|------|---------|---------|---------|
| DISABLED | 无 | 无 | 待机 |
| MANUAL | 手动设占空比 | 按需 | 测试/调试 |
| AUTO_TEMP | 自动温度 | 每 500ms | 生产应用 |

---

## 🔴 故障快速诊断

### 症状：加热片不热

```c
// 第一步：检查是否初始化
if (PTC_Init() != 0) {
    printf("Init failed!\r\n");
    return;
}

// 第二步：手动测试
PTC_SetMode(PTC_MODE_MANUAL);
PTC_SetDutyCycle(100);  // 全功率
HAL_Delay(5000);
// 加热片应该变热

// 第三步：检查占空比
uint8_t duty = PTC_GetDutyCycle();
printf("Duty: %d%%\r\n", duty);  // 应显示 100
```

### 症状：一直报警

```c
// 检查温度读数是否正常
float temp = AHT20_ReadTemp();
printf("Temperature: %.1f°C\r\n", temp);

// 验证报警温度设置
float alarm = PTC_GetAlarmTemp();
printf("Alarm temp: %.1f°C\r\n", alarm);

// 如果报警是误触发，清除它
if (temp < 48.0f) {  // 低于报警-2°C
    PTC_ClearAlarm();
}
```

### 症状：占空比不变

```c
// 检查工作模式
PTC_Mode_t mode = PTC_GetMode();
printf("Mode: %d\r\n", mode);  // 应该是 2 (AUTO_TEMP)

// 检查温度变化
float t1 = AHT20_ReadTemp();
HAL_Delay(1000);
float t2 = AHT20_ReadTemp();
printf("Temp change: %.1f -> %.1f\r\n", t1, t2);

// 如果温度在 33-37°C 范围内，占空比保持不变是正常的
```

---

## 📈 应用案例

### 案例 1：恒温箱（35°C ±2°C）

```c
void setup_incubator(void) {
    PTC_Init();
    PTC_SetMode(PTC_MODE_AUTO_TEMP);
    PTC_SetTargetTemp(35.0f);   // 恒温 35°C
    PTC_SetAlarmTemp(40.0f);    // 防护 40°C
}

void loop_incubator(void) {
    float temp = AHT20_ReadTemp();
    PTC_AutoControl(temp);
    
    if (PTC_IsAlarmed()) {
        printf("Incubator overheat!\r\n");
        // 启动风扇散热
    }
}
```

### 案例 2：渐进升温（20→35→20°C）

```c
// 阶段 1：快速升温 (20°C → 30°C)
PTC_SetTargetTemp(30.0f);
PTC_SetMode(PTC_MODE_AUTO_TEMP);
while (AHT20_ReadTemp() < 30.0f) {
    PTC_AutoControl(AHT20_ReadTemp());
    HAL_Delay(500);
}

// 阶段 2：精细调温 (30°C → 35°C)
PTC_SetTargetTemp(35.0f);
while (AHT20_ReadTemp() < 35.0f) {
    PTC_AutoControl(AHT20_ReadTemp());
    HAL_Delay(500);
}

// 阶段 3：保温 (35°C)
// 程序继续自动控制

// 阶段 4：冷却 (关闭加热)
PTC_Off();
while (AHT20_ReadTemp() > 25.0f) {
    HAL_Delay(1000);
}
```

### 案例 3：紧急停止

```c
void emergency_stop(void) {
    PTC_Off();                      // 停止加热
    FAN_SetSpeed(100);              // 全速冷却
    printf("EMERGENCY STOP!\r\n");
    
    // 等待温度恢复
    while (AHT20_ReadTemp() > 30.0f) {
        HAL_Delay(1000);
    }
}
```

---

## ⚡ 性能数据

| 指标 | 值 | 备注 |
|------|-----|------|
| PWM 频率 | 10 kHz | ±5% |
| 最小占空比 | 0% | 关闭 |
| 最大占空比 | 100% | 全功率 |
| 占空比步长 | 5% | 每次调整幅度 |
| 响应延迟 | ~500ms | 自动模式更新周期 |
| 超温反应 | <100ms | 立即停止 |

---

## 🎓 学习路线

1. **第一天**：阅读本快速参考，跑通示例代码
2. **第二天**：尝试手动模式控制
3. **第三天**：集成自动温度控制
4. **第四天**：联动其他设备（风扇、舵机）
5. **第五天**：调整参数、优化性能

---

## 📞 常见问题

**Q: 占空比能更新吗？**  
A: 可以。在自动模式下每 500ms 更新一次。手动模式可随时调整。

**Q: 能同时加热和冷却吗？**  
A: 不能。PTC 只加热。如需冷却，用风扇。可以 PTC + 风扇联动。

**Q: 超温报警后怎么恢复？**  
A: 温度降到 48°C 以下，调用 `PTC_ClearAlarm()`。

**Q: 怎样避免温度抖动？**  
A: 增加 `PTC_TEMP_HYSTERESIS`（滞后范围）或减少调用频率。

**Q: PWM 频率能改吗？**  
A: 不建议改。10kHz 最佳。改动需要修改硬件配置。

---

## 🔗 相关文档

- **详细文档**: `PTC_HEATER_README.md`
- **其他驱动**: `FAN_QUICK_REFERENCE.md`, `SERVO_QUICK_REFERENCE.md`
- **集成指南**: `INTEGRATION_GUIDE.md`

---

**版本**: 1.0  
**最后更新**: 2025-12-04

