# STM32 AHT20 和 BMP280 传感器驱动 - 完成报告

## 项目概述

已成功为 STM32F407 项目添加了完整的 **AHT20 温湿度传感器** 和 **BMP280 气压传感器** 驱动，通过 I2C1 总线与微控制器通讯。

## 新增文件清单

### 头文件
```
Core/Inc/
├── aht20.h      (AHT20传感器头文件)
└── bmp280.h     (BMP280传感器头文件)
```

### 驱动源代码
```
Core/Src/
├── aht20.c      (AHT20驱动实现 - 188行)
└── bmp280.c     (BMP280驱动实现 - 420行)
```

### 文档
```
STM32_Adaptive_Cooler/
├── SENSOR_DRIVER_README.md    (详细使用说明)
└── QUICK_START.md             (快速开始指南)
```

## 驱动特性

### AHT20 温湿度传感器驱动

**功能特性：**
- ✓ I2C通讯接口（地址0x38）
- ✓ 温度范围：-40°C ~ 85°C
- ✓ 湿度范围：0% ~ 100% RH
- ✓ 完整的初始化流程
- ✓ CRC8校验验证
- ✓ 软复位功能
- ✓ 自动数据分辨率转换

**提供的API函数：**
```c
uint8_t AHT20_Init(void);
uint8_t AHT20_StartMeasure(void);
uint8_t AHT20_ReadData(AHT20_Data_t *data);
uint8_t AHT20_GetTemperature(float *temp);
uint8_t AHT20_GetHumidity(float *humidity);
void AHT20_Reset(void);
```

### BMP280 气压传感器驱动

**功能特性：**
- ✓ I2C通讯接口（地址0x76或0x77）
- ✓ 气压范围：300 ~ 1100 hPa
- ✓ 温度范围：-40°C ~ 85°C
- ✓ 完整的校准数据读取
- ✓ 温度和气压补偿算法
- ✓ 自动海拔高度计算
- ✓ 多种工作模式支持
- ✓ 可配置过采样倍数（1X ~ 16X）
- ✓ IIR数字滤波器（系数0 ~ 16）

**提供的API函数：**
```c
uint8_t BMP280_Init(void);
uint8_t BMP280_ReadChipID(uint8_t *chip_id);
uint8_t BMP280_SetMode(uint8_t mode);
uint8_t BMP280_SetOversample(uint8_t osrs_t, uint8_t osrs_p);
uint8_t BMP280_SetFilter(uint8_t filter);
uint8_t BMP280_StartMeasure(void);
uint8_t BMP280_ReadData(BMP280_Data_t *data);
uint8_t BMP280_GetTemperature(float *temp);
uint8_t BMP280_GetPressure(float *pressure);
uint8_t BMP280_GetAltitude(float *altitude);
void BMP280_SoftReset(void);
```

## I2C 硬件配置

### I2C1 接口配置
- **总线**：I2C1
- **SCL 引脚**：PB6
- **SDA 引脚**：PB7
- **波特率**：100 kHz（标准模式）
- **上拉电阻**：4.7kΩ ~ 10kΩ（建议）
- **去耦电容**：100nF（建议）

### 传感器I2C地址
| 传感器 | I2C地址 | 说明 |
|--------|---------|------|
| AHT20  | 0x38    | 固定地址（7位） |
| BMP280 | 0x76    | 默认地址（SDO=0） |
| BMP280 | 0x77    | 可选地址（SDO=1） |

## main.c 集成

### 初始化代码
```c
/* 初始化LED */
LED_GPIO_Config();

/* 初始化AHT20温湿度传感器 */
if (AHT20_Init() == 0) {
    printf("AHT20 initialized successfully\r\n");
    LED1_ON;   /* 红灯亮表示初始化成功 */
} else {
    printf("AHT20 initialization failed\r\n");
    LED1_OFF;
}

/* 初始化BMP280气压传感器 */
if (BMP280_Init() == 0) {
    printf("BMP280 initialized successfully\r\n");
    LED2_ON;   /* 绿灯亮表示初始化成功 */
} else {
    printf("BMP280 initialization failed\r\n");
    LED2_OFF;
}
```

### 主循环数据读取
- 每2秒读取一次传感器数据
- AHT20读取：温度、湿度
- BMP280读取：温度、气压、高度
- UART输出数据
- LED指示状态

### printf 重定向
- 添加了 `fputc()` 函数重定向
- 所有printf输出通过USART2发送
- 波特率配置与原USART2一致

## 数据结构

### AHT20_Data_t
```c
typedef struct {
    float temperature;      /* 温度值 (°C) */
    float humidity;         /* 湿度值 (%RH) */
    uint8_t status;         /* 设备状态 */
    uint8_t crc;           /* CRC校验值 */
} AHT20_Data_t;
```

### BMP280_Data_t
```c
typedef struct {
    float temperature;      /* 温度值 (°C) */
    float pressure;         /* 大气压力 (Pa) */
    float altitude;         /* 海拔高度 (m) */
} BMP280_Data_t;
```

### BMP280_Calib_t
```c
typedef struct {
    uint16_t T1;  int16_t  T2;  int16_t  T3;
    uint16_t P1;  int16_t  P2;  int16_t  P3;
    int16_t  P4;  int16_t  P5;  int16_t  P6;
    int16_t  P7;  int16_t  P8;  int16_t  P9;
} BMP280_Calib_t;
```

## 预期输出示例

```
AHT20 initialized successfully
BMP280 initialized successfully
AHT20 - Temp: 25.50°C, Humidity: 45.30%
BMP280 - Temp: 25.48°C, Pressure: 1013.25 hPa, Altitude: 25.45 m

AHT20 - Temp: 25.52°C, Humidity: 45.28%
BMP280 - Temp: 25.49°C, Pressure: 1013.26 hPa, Altitude: 25.32 m

AHT20 - Temp: 25.51°C, Humidity: 45.29%
BMP280 - Temp: 25.50°C, Pressure: 1013.24 hPa, Altitude: 25.55 m
```

## LED 指示含义

| LED | 颜色 | 功能 |
|-----|------|------|
| LED1 | 红 | AHT20状态（亮=工作、灭=错误） |
| LED2 | 绿 | BMP280状态（亮=工作、灭=错误） |
| LED3 | 蓝 | 程序运行指示（闪烁=正常） |

## 编译集成步骤

### 1. 添加源文件到构建系统

**如果使用CMake：**
在 `CMakeLists.txt` 中添加：
```cmake
set(SOURCE_FILES
    # ... 现有文件 ...
    Core/Src/aht20.c
    Core/Src/bmp280.c
)
```

**如果使用MDK-ARM：**
- 在项目中添加 aht20.c 和 bmp280.c
- 包含路径添加 Core/Inc

### 2. 包含路径

确保编译器能找到头文件：
```
-I./Core/Inc
```

### 3. 浮点运算

由于驱动使用了浮点运算，确保：
- 编译时启用浮点库
- 或在 printf 中正确处理浮点数

### 4. 编译和烧录

```bash
# CMake构建
mkdir build
cd build
cmake ..
make

# 烧录到STM32
st-flash write STM32_Adaptive_Cooler.bin 0x08000000
```

## 校准和调整

### BMP280 海拔计算

海拔计算使用标准气压 101325 Pa，如需精确值，可修改：
```c
#define SEA_LEVEL_PRESSURE      101325
```

### 传感器响应时间

- **AHT20**：约 75ms（初始化） + 75ms（测量）
- **BMP280**：约 125ms（最大过采样）

### 温度补偿

两个传感器的温度测量可能有偏差，可在应用层调整。

## 测试建议

### 1. 通讯测试
```c
uint8_t chip_id;
BMP280_ReadChipID(&chip_id);
if (chip_id == 0x58) {
    // BMP280 通讯正常
}
```

### 2. 数据准确性测试
- 与标准仪器对比
- 在不同温度和气压下测试
- 验证海拔计算的准确性

### 3. 长期稳定性测试
- 连续运行24小时
- 监测数据漂移
- 检查是否有异常值

## 常见问题解决

| 问题 | 症状 | 解决方案 |
|------|------|---------|
| I2C通讯失败 | 初始化返回1 | 检查SCL/SDA连接、上拉电阻、电源电压 |
| CRC校验失败 | AHT20_ReadData返回1 | 检查I2C信号完整性、总线干扰 |
| 数据跳变 | 读取值变化大 | 添加去耦电容、检查接地 |
| 温度不准 | 温度值与实际相差大 | 校准传感器或提高过采样倍数 |
| 气压异常 | 高度计算错误 | 验证SEA_LEVEL_PRESSURE设置 |

## 后续优化建议

1. **中断驱动**：改为中断模式而不是轮询
2. **滤波算法**：加入均值滤波或卡尔曼滤波
3. **数据存储**：添加SD卡或Flash存储功能
4. **网络传输**：集成WiFi或蓝牙模块
5. **功耗优化**：使用低功耗模式
6. **实时显示**：集成LCD或OLED显示

## 文件大小统计

```
aht20.h         : ~100 行
aht20.c         : ~188 行
bmp280.h        : ~150 行
bmp280.c        : ~420 行
main.c 修改     : ~50 行

总计：~908 行代码
```

## 参考资源

- AHT20 数据手册
- BMP280 数据手册
- STM32F407 参考手册
- I2C通讯协议标准

## 支持和维护

所有驱动代码都包含详细注释和错误处理，易于理解和维护。如有问题，可参考：
1. SENSOR_DRIVER_README.md - 详细API文档
2. QUICK_START.md - 快速开始指南
3. 代码注释 - 每个函数都有说明

## 总结

✓ 完整的传感器驱动实现
✓ 合理的错误处理机制
✓ 清晰的API接口设计
✓ 详细的代码文档
✓ 集成到main.c应用程序
✓ LED和UART调试输出
✓ 现成可用的代码

**项目已完成，可直接编译和运行！**
