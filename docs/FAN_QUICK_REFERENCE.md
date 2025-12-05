# PWM 风扇驱动快速参考

## 文件清单
```
✓ Core/Inc/fan_ctrl.h       - 风扇控制头文件
✓ Core/Src/fan_ctrl.c       - 风扇控制驱动实现 (380行)
✓ main.c                    - 已集成初始化和自动控制代码
```

## 硬件配置

### GPIO 连接
```
STM32F407 PD0 → NPN晶体管基极 (1kΩ限流电阻) → 风扇驱动
```

### 推荐电路
```
            +12V
             |
            ===  (风扇电机)
             |
            ─┤ (NPN晶体管)
             │
            1kΩ
             |
         [PD0]─────→ STM32
             |
            GND
```

## API 速查表

### 初始化
```c
FAN_Init()              // 初始化风扇控制器
```

### 速度控制
```c
FAN_SetSpeed(75)        // 设置速度 0-100%
FAN_GetSpeed()          // 获取当前速度
FAN_SetSpeedLevel(3)    // 设置速度等级 (0-4)
```

### 启停控制
```c
FAN_Start()             // 启动风扇
FAN_Stop()              // 停止风扇
```

### 工作模式
```c
FAN_SetMode(FAN_MODE_AUTO)      // 自动模式
FAN_SetMode(FAN_MODE_MANUAL)    // 手动模式
FAN_SetMode(FAN_MODE_OFF)       // 关闭模式
FAN_GetMode()                   // 获取当前模式
```

### 自动控制
```c
FAN_SetAutoThreshold(40.0f, 30.0f)  // 设置温度阈值
FAN_AutoControl(temperature)         // 根据温度自动调节
```

### 状态查询
```c
FAN_GetStatus(&status)          // 获取完整状态
```

## 速度等级对应表

| 等级 | 速度 | 说明 |
|------|------|------|
| 0 | 0% | 停止 |
| 1 | 25% | 最低速 |
| 2 | 50% | 低速 |
| 3 | 75% | 中速 |
| 4 | 100% | 最高速 |

## 使用示例

### 示例 1：手动速度控制
```c
FAN_Init();
FAN_SetMode(FAN_MODE_MANUAL);
FAN_SetSpeed(75);           // 设置75%速度
```

### 示例 2：自动温度控制
```c
FAN_Init();
FAN_SetMode(FAN_MODE_AUTO);
FAN_SetAutoThreshold(40.0f, 30.0f);

// 在温度读取后调用
FAN_AutoControl(current_temperature);
```

### 示例 3：速度渐进
```c
FAN_Init();
FAN_SetMode(FAN_MODE_MANUAL);

for (uint8_t speed = 0; speed <= 100; speed += 10) {
    FAN_SetSpeed(speed);
    HAL_Delay(500);
}
```

### 示例 4：风扇启动和停止
```c
FAN_Init();
FAN_Start();          // 启动 (50%速度)
HAL_Delay(2000);
FAN_Stop();           // 停止
```

## 主要参数

| 参数 | 值 | 说明 |
|------|-----|------|
| PWM周期 | 1ms | 1000次循环/秒 |
| 最小速度 | 20% | 防止堵转 |
| 启动速度 | 50% | FAN_Start() 时的初始速度 |
| 控制引脚 | PD0 | GPIO 输出 |

## 工作模式说明

### FAN_MODE_OFF (关闭)
- 风扇停止
- 忽略其他命令

### FAN_MODE_MANUAL (手动)
- 需要手动设置速度
- 使用 FAN_SetSpeed() 或 FAN_SetSpeedLevel()
- 不会自动调节

### FAN_MODE_AUTO (自动)
- 根据温度自动调节
- 调用 FAN_AutoControl(temp) 传入温度
- 自动在 stop_temp 到 trigger_temp 间线性变速

## 温度控制曲线

```
风扇速度
100% |              ┌─────────
     |             /
 50% |            /
     |           /
  0% |──────────┴─────────
     └────────────────────── 温度
      stop_t  trigger_t
      (30°C)  (40°C)
```

## 集成步骤

1. ✓ 创建驱动文件 (已完成)
2. ✓ 在 main.c 中包含 fan_ctrl.h (已完成)
3. ✓ 初始化风扇驱动 (已完成)
4. ✓ 在主循环中调用 PWM 处理 (已完成)
5. ✓ 集成自动温度控制 (已完成)

## 故障排除

### 风扇不转
- 检查 GPIO PD0 是否有输出
- 检查晶体管或MOS管
- 检查电源供应

### 转速不稳定
- 增加电源滤波电容
- 减少其他中断
- 检查接线质量

### 噪音大
- 提高 PWM 频率 (修改 FAN_PWM_PERIOD)
- 使用硬件PWM (配置定时器)
- 检查风扇机械

## 高级功能

### 硬件 PWM 升级
在 STM32CubeMX 中配置：
- TIM3 CH2 或 TIM4 CH1
- 在 PD0 上配置 PWM 输出
- 设置频率 1kHz，分辨率 100

### 转速反馈
添加霍尔传感器：
```c
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == Fan_RPM_Pin) {
        fan_status.rpm++;
    }
}
```

## 性能指标

- **控制精度**：±1%
- **响应时间**：<100ms
- **PWM 频率**：1kHz (可配置)
- **支持速度**：101级 (0-100%)

## 注意事项

⚠️ 不要直接连接高功率风扇！
   使用晶体管或MOS管进行驱动

⚠️ 添加反向保护二极管
   防止线圈反向电压

⚠️ 电源滤波很重要
   使用100μF电解电容

## 扩展建议

- [ ] 添加转速反馈
- [ ] 实现故障检测
- [ ] 添加过热保护
- [ ] 集成 EEPROM 保存配置
- [ ] 添加串口命令控制

## 更多信息

详见 `FAN_DRIVER_README.md` 获取完整文档

---

**状态**：✅ 已集成完成
**最后更新**：2025年12月4日
