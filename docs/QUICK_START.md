# 传感器驱动快速参考

## 文件创建清单

✓ **AHT20 温湿度传感器**
  - `Core/Inc/aht20.h` - 头文件
  - `Core/Src/aht20.c` - 驱动实现 (188行)

✓ **BMP280 气压传感器**
  - `Core/Inc/bmp280.h` - 头文件
  - `Core/Src/bmp280.c` - 驱动实现 (420行)

✓ **main.c 集成**
  - 添加了AHT20和BMP280的初始化代码
  - 添加了周期性读取传感器数据的代码
  - 添加了printf重定向到USART2的代码

## I2C 地址配置

| 传感器 | I2C地址 | 说明 |
|--------|---------|------|
| AHT20  | 0x38    | 固定地址 |
| BMP280 | 0x76    | SDO=0（默认）|
| BMP280 | 0x77    | SDO=1（可选）|

## 快速启动步骤

### 1. 在 CMakeLists.txt 中添加源文件

如果使用CMake构建，确保以下源文件被包含：

```cmake
set(SOURCE_FILES
    # ... 现有文件 ...
    Core/Src/aht20.c
    Core/Src/bmp280.c
)
```

### 2. 电路连接

```
AHT20 和 BMP280:
    3.3V ----+----+
             |    |
            VCC  VCC
     AHT20    BMP280
             |    |
            GND--GND
             |    |
            SDA  SDA (PB7)
             |    |
            SCL--SCL (PB6)
```

### 3. 编译并烧录

```bash
# 构建项目
cmake --build build

# 烧录到STM32
# 使用ST-Link或其他编程工具
```

### 4. 串口监视器输出示例

```
AHT20 initialized successfully
BMP280 initialized successfully
AHT20 - Temp: 25.50°C, Humidity: 45.30%
BMP280 - Temp: 25.48°C, Pressure: 1013.25 hPa, Altitude: 25.45 m

AHT20 - Temp: 25.52°C, Humidity: 45.28%
BMP280 - Temp: 25.49°C, Pressure: 1013.26 hPa, Altitude: 25.32 m
```

## API 速查表

### AHT20

| 函数 | 功能 | 返回 |
|------|------|------|
| `AHT20_Init()` | 初始化 | 0/1 |
| `AHT20_ReadData(data)` | 读取完整数据 | 0/1 |
| `AHT20_GetTemperature(temp)` | 获取温度(°C) | 0/1 |
| `AHT20_GetHumidity(humidity)` | 获取湿度(%RH) | 0/1 |
| `AHT20_StartMeasure()` | 启动测量 | 0/1 |
| `AHT20_Reset()` | 软复位 | void |

### BMP280

| 函数 | 功能 | 返回 |
|------|------|------|
| `BMP280_Init()` | 初始化 | 0/1 |
| `BMP280_ReadData(data)` | 读取完整数据 | 0/1 |
| `BMP280_GetTemperature(temp)` | 获取温度(°C) | 0/1 |
| `BMP280_GetPressure(pressure)` | 获取气压(Pa) | 0/1 |
| `BMP280_GetAltitude(altitude)` | 获取高度(m) | 0/1 |
| `BMP280_SetMode(mode)` | 设置工作模式 | 0/1 |
| `BMP280_SetOversample(osrs_t, osrs_p)` | 设置过采样 | 0/1 |
| `BMP280_SetFilter(filter)` | 设置滤波器 | 0/1 |

## 使用示例代码

### 基础示例

```c
#include "aht20.h"
#include "bmp280.h"

int main(void) {
    // ... HAL 初始化 ...
    
    // 初始化传感器
    AHT20_Init();
    BMP280_Init();
    
    while (1) {
        float temp, humidity, pressure, altitude;
        
        // 读取AHT20
        if (AHT20_GetTemperature(&temp) == 0) {
            AHT20_GetHumidity(&humidity);
            printf("Temp: %.2f°C, Humidity: %.2f%%\r\n", temp, humidity);
        }
        
        // 读取BMP280
        if (BMP280_GetTemperature(&temp) == 0) {
            BMP280_GetPressure(&pressure);
            BMP280_GetAltitude(&altitude);
            printf("Pressure: %.2f hPa, Altitude: %.2f m\r\n", 
                   pressure/100, altitude);
        }
        
        HAL_Delay(2000);
    }
    
    return 0;
}
```

## 故障排除

| 问题 | 解决方案 |
|------|---------|
| I2C通讯失败 | 检查SCL/SDA连接、上拉电阻(4.7k-10k)、电源 |
| 初始化失败 | 验证I2C地址、芯片ID、传感器电源 |
| 数据不稳定 | 添加去耦电容(100nF)、检查接线 |
| 温度差异大 | 这是正常的，芯片精度不同 |
| 气压值异常 | 调整 SEA_LEVEL_PRESSURE 常数 |

## 参考资源

- AHT20 数据手册：温湿度测量范围 -40°C ~ 85°C, 0-100% RH
- BMP280 数据手册：气压测量范围 300-1100 hPa, -40°C ~ 85°C
- I2C 规范：标准模式 100 kHz, 快速模式 400 kHz
- STM32F407 参考手册：I2C1 在 PB6/PB7

## 代码统计

- **AHT20 驱动**：~188 行代码
- **BMP280 驱动**：~420 行代码
- **总计**：~608 行传感器驱动代码 + ~50 行集成代码

## 关键特性

✓ 完整的I2C驱动实现
✓ 校准数据处理和温度补偿
✓ CRC校验验证
✓ 错误处理和异常管理
✓ 清晰的API接口
✓ 详细的代码注释
✓ 支持UART数据输出
✓ LED指示灯反馈
