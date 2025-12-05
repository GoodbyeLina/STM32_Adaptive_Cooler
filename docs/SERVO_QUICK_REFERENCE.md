# 🚪 SG90 舵机 - 快速参考

## ⚡ 5分钟快速开始

### 1. 硬件连接
```
PA5 → [1kΩ电阻] → SG90 Signal (Orange)
5V  → SG90 VCC (Red) + [100μF电容] → GND
GND → SG90 GND (Brown)
```

### 2. 初始化
```c
SERVO_Init();
SERVO_SetMode(SERVO_MODE_MANUAL);  // 或 AUTO_TEMP
```

### 3. 基本操作
```c
SERVO_OpenWindow();     // 打开窗户 (180°)
SERVO_CloseWindow();    // 关闭窗户 (0°)
SERVO_HalfOpenWindow(); // 半开 (90°)
```

---

## 📊 API 速查表

### 位置控制
| 函数 | 功能 | 返回值 |
|------|------|--------|
| `SERVO_SetPosition(angle)` | 转到角度 (0-180°) | 0=成功 |
| `SERVO_GetPosition()` | 获取当前角度 | 0-180° |
| `SERVO_OpenWindow()` | 打开 (180°) | 0=成功 |
| `SERVO_CloseWindow()` | 关闭 (0°) | 0=成功 |
| `SERVO_HalfOpenWindow()` | 半开 (90°) | 0=成功 |

### 工作模式
| 函数 | 功能 |
|------|------|
| `SERVO_SetMode(mode)` | 设置模式 (MANUAL/AUTO_TEMP/DISABLED) |
| `SERVO_GetMode()` | 获取当前模式 |

### 自动控制
| 函数 | 功能 |
|------|------|
| `SERVO_AutoControl(temp)` | 根据温度自动控制 |
| `SERVO_SetAutoThreshold(open, close)` | 设置温度阈值 |

### 运动控制
| 函数 | 功能 | 返回值 |
|------|------|--------|
| `SERVO_IsMoving()` | 是否在运动 | 1=运动, 0=停止 |
| `SERVO_WaitMove(ms)` | 等待运动完成 | 0=完成, 1=超时 |

### PWM 处理
| 函数 | 功能 | 调用周期 |
|------|------|----------|
| `SERVO_PWM_Process()` | PWM 处理 | 1ms 定时 |
| `SERVO_ControlDirect(us)` | 直接设置脉宽 | 需要 |

---

## 🎯 位置定义

| 位置名称 | 角度 | 脉宽 | 应用 |
|---------|------|------|------|
| 关闭 | 0° | 1.0ms | 窗户关闭 |
| 半开 | 90° | 1.5ms | 通风 |
| 打开 | 180° | 2.0ms | 窗户打开 |

---

## 💡 常用代码片段

### 手动控制示例
```c
SERVO_Init();
SERVO_SetMode(SERVO_MODE_MANUAL);

// 关闭窗户
SERVO_CloseWindow();
SERVO_WaitMove(2000);  // 等待 2 秒

// 打开窗户
SERVO_OpenWindow();
SERVO_WaitMove(2000);
```

### 自动控制示例
```c
SERVO_Init();
SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
SERVO_SetAutoThreshold(38.0f, 28.0f);

// 在主循环中
SERVO_AutoControl(current_temperature);
```

### 角度控制示例
```c
// 转到 45°
SERVO_SetPosition(45);
SERVO_WaitMove(1500);

// 转到 135°
SERVO_SetPosition(135);
SERVO_WaitMove(1500);
```

### 查询状态
```c
uint8_t angle = SERVO_GetPosition();
uint8_t moving = SERVO_IsMoving();
SERVO_Status_t status;
SERVO_GetStatus(&status);

printf("角度: %d°, 运动: %s\r\n", angle, moving ? "是" : "否");
```

---

## ⚙️ 配置参数

### 工作频率
```c
#define SERVO_PWM_FREQ  50      // Hz
#define SERVO_PWM_PERIOD 20000  // us
```

### 脉宽范围
```c
#define SERVO_PULSE_MIN  1000   // 1.0ms (0°)
#define SERVO_PULSE_MID  1500   // 1.5ms (90°)
#define SERVO_PULSE_MAX  2000   // 2.0ms (180°)
```

### 时间参数
```c
#define SERVO_MOVE_TIME  1000   // 运动时间 (ms)
```

### 默认温度阈值
```c
#define SERVO_TEMP_OPEN_DEFAULT  38.0f   // 打开温度
#define SERVO_TEMP_CLOSE_DEFAULT 28.0f   // 关闭温度
```

---

## 🔍 故障快速诊断

| 问题 | 原因 | 解决方案 |
|------|------|--------|
| 舵机不转 | 电源不足 | 检查 5V 电源 (≥200mA) |
| 舵机抖动 | PWM 频率不准 | 确保 1ms 定时准确 |
| 转动角度不对 | 硬件问题或校准 | 尝试调整脉宽范围 |
| 自动控制不工作 | 模式设置错误 | 检查 `SERVO_GetMode()` |

---

## 📌 集成检查清单

- [ ] PA5 GPIO 正确连接
- [ ] 舵机电源 5V (≥200mA)
- [ ] 信号线有 1kΩ 限流电阻
- [ ] 电源端有 100-470μF 电解电容
- [ ] `servo_ctrl.h/.c` 已添加到项目
- [ ] `#include "servo_ctrl.h"` 已添加到 main.c
- [ ] `SERVO_Init()` 在初始化中调用
- [ ] `SERVO_PWM_Process()` 在 1ms 定时中调用
- [ ] 编译无误
- [ ] 烧录并测试

---

## 🚀 集成步骤

### 第1步: 编译配置
在 `CMakeLists.txt` 中添加:
```cmake
Core/Src/servo_ctrl.c
```

### 第2步: 编译
```bash
cmake --preset debug
cmake --build build/Debug
```

### 第3步: 烧录
```bash
st-flash write build/Debug/STM32_Adaptive_Cooler.bin 0x08000000
```

### 第4步: 测试
打开串口监视器 (115200 bps)，应该看到:
```
Servo controller initialized successfully
Servo Position: 0° (Stopped)
```

---

## 📈 工作模式对比

### MANUAL 模式 (手动)
```
用户指定角度 → SERVO_SetPosition(angle)
             → SERVO_OpenWindow() / SERVO_CloseWindow()
             → 舵机转到指定位置
```

### AUTO_TEMP 模式 (自动温度)
```
温度读取 → 与阈值比较
        → T > 打开阈值: 打开窗户 (180°)
        → T < 关闭阈值: 关闭窗户 (0°)
        → 在两者之间: 保持当前状态
```

### DISABLED 模式 (禁用)
```
舵机不动作，保持当前位置
```

---

## 💻 集成到系统

### 与风扇联动
```c
void adaptive_cooling(float temperature) {
    // 自动风扇
    FAN_AutoControl(temperature);
    
    // 自动窗户
    SERVO_AutoControl(temperature);
    
    // 显示状态
    printf("Temp: %.1f°C, Fan: %d%%, Window: %d°\r\n",
           temperature, FAN_GetSpeed(), SERVO_GetPosition());
}
```

### 在主循环中
```c
while (1) {
    // 每 2 秒更新一次
    if (current_time - last_time >= 2000) {
        float temp;
        AHT20_GetTemperature(&temp);
        
        SERVO_AutoControl(temp);
        FAN_AutoControl(temp);
        
        last_time = current_time;
    }
    
    // 每 1ms PWM 处理
    SERVO_PWM_Process();
    FAN_PWM_ProcessFast();
}
```

---

## 📞 更多帮助

- 详细 API 说明: `SERVO_DRIVER_README.md`
- 项目完成总结: `PROJECT_COMPLETION.md`
- 集成指南: `INTEGRATION_GUIDE.md`
- 故障排查: `SERVO_DRIVER_README.md` 的故障排除部分

---

**版本**: 1.0  
**最后更新**: 2025-12-04  
**状态**: ✅ 生产就绪
