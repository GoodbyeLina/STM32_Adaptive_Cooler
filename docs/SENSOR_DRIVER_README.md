# AHT20 和 BMP280 传感器驱动使用说明

## 文件列表

### 头文件
- `Core/Inc/aht20.h` - AHT20温湿度传感器驱动头文件
- `Core/Inc/bmp280.h` - BMP280气压传感器驱动头文件

### 源文件
- `Core/Src/aht20.c` - AHT20温湿度传感器驱动实现
- `Core/Src/bmp280.c` - BMP280气压传感器驱动实现

## 硬件连接

### I2C总线配置
- **I2C1总线**：SCL = PB6, SDA = PB7
- **波特率**：100 kHz

### AHT20传感器连接
- **I2C地址**：0x38（7位地址）
- **VCC**：连接到3.3V
- **GND**：连接到GND
- **SCL**：连接到I2C1_SCL (PB6)
- **SDA**：连接到I2C1_SDA (PB7)

### BMP280传感器连接
- **I2C地址**：0x76（SDO=0, 默认）或 0x77（SDO=1）
- **VCC**：连接到3.3V
- **GND**：连接到GND
- **SCL**：连接到I2C1_SCL (PB6)
- **SDA**：连接到I2C1_SDA (PB7)

## API接口说明

### AHT20 API

#### 初始化
```c
uint8_t AHT20_Init(void);
```
- 功能：初始化AHT20传感器
- 返回值：0 = 成功，1 = 失败

#### 读取温湿度数据
```c
uint8_t AHT20_ReadData(AHT20_Data_t *data);
```
- 功能：读取完整的温湿度数据
- 参数：data - 指向AHT20_Data_t结构体的指针
- 返回值：0 = 成功，1 = 失败

#### 获取温度
```c
uint8_t AHT20_GetTemperature(float *temp);
```
- 功能：获取温度值
- 参数：temp - 温度值指针（°C）
- 返回值：0 = 成功，1 = 失败

#### 获取湿度
```c
uint8_t AHT20_GetHumidity(float *humidity);
```
- 功能：获取湿度值
- 参数：humidity - 湿度值指针（%RH）
- 返回值：0 = 成功，1 = 失败

#### 软复位
```c
void AHT20_Reset(void);
```
- 功能：软复位AHT20传感器

### BMP280 API

#### 初始化
```c
uint8_t BMP280_Init(void);
```
- 功能：初始化BMP280传感器
- 返回值：0 = 成功，1 = 失败

#### 读取气压/温度/高度数据
```c
uint8_t BMP280_ReadData(BMP280_Data_t *data);
```
- 功能：读取气压、温度和海拔高度数据
- 参数：data - 指向BMP280_Data_t结构体的指针
- 返回值：0 = 成功，1 = 失败

#### 获取温度
```c
uint8_t BMP280_GetTemperature(float *temp);
```
- 功能：获取温度值
- 参数：temp - 温度值指针（°C）
- 返回值：0 = 成功，1 = 失败

#### 获取气压
```c
uint8_t BMP280_GetPressure(float *pressure);
```
- 功能：获取气压值
- 参数：pressure - 气压值指针（Pa）
- 返回值：0 = 成功，1 = 失败

#### 获取高度
```c
uint8_t BMP280_GetAltitude(float *altitude);
```
- 功能：获取海拔高度
- 参数：altitude - 高度指针（m）
- 返回值：0 = 成功，1 = 失败

#### 设置工作模式
```c
uint8_t BMP280_SetMode(uint8_t mode);
```
- 功能：设置BMP280工作模式
- 参数：mode - BMP280_MODE_SLEEP / BMP280_MODE_FORCED / BMP280_MODE_NORMAL
- 返回值：0 = 成功，1 = 失败

#### 设置过采样
```c
uint8_t BMP280_SetOversample(uint8_t osrs_t, uint8_t osrs_p);
```
- 功能：设置温度和气压过采样倍数
- 参数：osrs_t - 温度过采样，osrs_p - 气压过采样
- 可选值：BMP280_OVERSAMPLE_SKIP/1X/2X/4X/8X/16X
- 返回值：0 = 成功，1 = 失败

#### 设置滤波器
```c
uint8_t BMP280_SetFilter(uint8_t filter);
```
- 功能：设置IIR滤波器系数
- 参数：filter - BMP280_FILTER_OFF / 2 / 4 / 8 / 16
- 返回值：0 = 成功，1 = 失败

## 使用示例

### 基本使用示例

```c
#include "aht20.h"
#include "bmp280.h"

void sensor_demo(void)
{
    float temperature, humidity, pressure, altitude;
    
    /* 初始化传感器 */
    if (AHT20_Init() != 0) {
        printf("AHT20 init failed\r\n");
        return;
    }
    
    if (BMP280_Init() != 0) {
        printf("BMP280 init failed\r\n");
        return;
    }
    
    /* 循环读取数据 */
    while (1) {
        /* 读取AHT20数据 */
        if (AHT20_GetTemperature(&temperature) == 0) {
            AHT20_GetHumidity(&humidity);
            printf("AHT20: Temp=%.2f°C, Humidity=%.2f%%\r\n", temperature, humidity);
        }
        
        /* 读取BMP280数据 */
        if (BMP280_GetTemperature(&temperature) == 0) {
            BMP280_GetPressure(&pressure);
            BMP280_GetAltitude(&altitude);
            printf("BMP280: Temp=%.2f°C, Pressure=%.2f hPa, Altitude=%.2f m\r\n", 
                   temperature, pressure / 100.0f, altitude);
        }
        
        HAL_Delay(2000);
    }
}
```

### 在main.c中的集成

已在main.c中添加了以下功能：

1. **传感器初始化**：在main函数中初始化AHT20和BMP280
2. **周期性读取**：每2秒读取一次传感器数据
3. **LED指示**：
   - 红灯(LED1)：AHT20状态指示
   - 绿灯(LED2)：BMP280状态指示
   - 蓝灯(LED3)：程序运行指示（闪烁）
4. **UART输出**：通过USART2输出传感器数据

## 数据结构

### AHT20_Data_t 结构体

```c
typedef struct {
    float temperature;      /* 温度值 (°C) */
    float humidity;         /* 湿度值 (%RH) */
    uint8_t status;         /* 设备状态 */
    uint8_t crc;           /* CRC校验值 */
} AHT20_Data_t;
```

### BMP280_Data_t 结构体

```c
typedef struct {
    float temperature;      /* 温度值 (°C) */
    float pressure;         /* 大气压力 (Pa) */
    float altitude;         /* 海拔高度 (m) */
} BMP280_Data_t;
```

## 特点

### AHT20驱动特点
- ✓ 完整的初始化和测量流程
- ✓ CRC校验验证
- ✓ 支持软复位
- ✓ 自动进行分辨率转换
- ✓ 温度范围：-40°C ~ 85°C
- ✓ 湿度范围：0% ~ 100% RH

### BMP280驱动特点
- ✓ 完整的校准数据读取和处理
- ✓ 温度和气压补偿算法
- ✓ 自动计算海拔高度
- ✓ 支持多种工作模式
- ✓ 可配置过采样倍数
- ✓ IIR滤波器支持
- ✓ 温度范围：-40°C ~ 85°C
- ✓ 气压范围：300 ~ 1100 hPa

## 注意事项

1. **I2C时序**：I2C速率设置为100 kHz，确保传感器正常通讯
2. **电源去耦**：建议在传感器电源脚靠近器件处连接100nF去耦电容
3. **上拉电阻**：I2C总线需要上拉电阻（4.7kΩ ~ 10kΩ）
4. **传感器响应时间**：
   - AHT20：约75ms
   - BMP280：约125ms（最大过采样设置）
5. **CRC校验**：AHT20使用CRC8校验，驱动已自动验证
6. **温度补偿**：BMP280内置温度补偿，无需外部处理

## 调试建议

1. 使用串口监视器查看初始化和数据输出
2. 检查I2C通讯是否正常（可用示波器或逻辑分析仪）
3. 验证传感器I2C地址是否正确
4. 检查电源和接地连接
5. 查看LED指示灯状态判断传感器工作状态

## 常见问题

**Q: 初始化失败？**
- A: 检查I2C硬件连接、电源、和I2C地址设置

**Q: 数据读取不稳定？**
- A: 检查I2C总线上拉电阻和去耦电容

**Q: 气压值不准确？**
- A: 确保设置了正确的海平面气压值（SEA_LEVEL_PRESSURE）

**Q: 温度数据差异较大？**
- A: 这是正常的，两个芯片的温度传感器特性不同
