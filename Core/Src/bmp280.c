/**
  ******************************************************************************
  * @file    bmp280.c
  * @author  STM32
  * @version V1.0
  * @date    2025-xx-xx
  * @brief   BMP280气压传感器驱动代码
  ******************************************************************************
  * @attention
  *
  * BMP280 通过 I2C 总线与 STM32 通讯
  * I2C地址: 0x76 (SDO=0) 或 0x77 (SDO=1)
  *
  ******************************************************************************
  */

#include "bmp280.h"
#include <math.h>
#include <string.h>

static BMP280_Calib_t BMP280_Calib = {0};    /* 校准数据 */
static int32_t t_fine = 0;                   /* 用于温度补偿 */

/**
  * @brief  读取单个寄存器
  * @param  reg: 寄存器地址
  * @param  data: 数据缓冲区指针
  * @retval 0: 成功, 1: 失败
  */
static uint8_t BMP280_ReadReg(uint8_t reg, uint8_t *data)
{
    if (HAL_I2C_Master_Transmit(&hi2c1, (BMP280_I2C_ADDR << 1), &reg, 1, 1000) != HAL_OK) {
        return 1;
    }
    
    if (HAL_I2C_Master_Receive(&hi2c1, (BMP280_I2C_ADDR << 1), data, 1, 1000) != HAL_OK) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  读取多个寄存器
  * @param  reg: 起始寄存器地址
  * @param  data: 数据缓冲区指针
  * @param  length: 读取字节数
  * @retval 0: 成功, 1: 失败
  */
static uint8_t BMP280_ReadRegs(uint8_t reg, uint8_t *data, uint8_t length)
{
    if (HAL_I2C_Master_Transmit(&hi2c1, (BMP280_I2C_ADDR << 1), &reg, 1, 1000) != HAL_OK) {
        return 1;
    }
    
    if (HAL_I2C_Master_Receive(&hi2c1, (BMP280_I2C_ADDR << 1), data, length, 1000) != HAL_OK) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  写入单个寄存器
  * @param  reg: 寄存器地址
  * @param  data: 要写入的数据
  * @retval 0: 成功, 1: 失败
  */
static uint8_t BMP280_WriteReg(uint8_t reg, uint8_t data)
{
    uint8_t buffer[2] = {reg, data};
    
    if (HAL_I2C_Master_Transmit(&hi2c1, (BMP280_I2C_ADDR << 1), buffer, 2, 1000) != HAL_OK) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  读取校准数据
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
static uint8_t BMP280_ReadCalibData(void)
{
    uint8_t calib_data[24] = {0};
    
    /* 读取校准数据 */
    if (BMP280_ReadRegs(BMP280_CALIB_DATA_REG, calib_data, 24) != 0) {
        return 1;
    }
    
    /* 解析校准数据 */
    BMP280_Calib.T1 = (uint16_t)((calib_data[1] << 8) | calib_data[0]);
    BMP280_Calib.T2 = (int16_t)((calib_data[3] << 8) | calib_data[2]);
    BMP280_Calib.T3 = (int16_t)((calib_data[5] << 8) | calib_data[4]);
    
    BMP280_Calib.P1 = (uint16_t)((calib_data[7] << 8) | calib_data[6]);
    BMP280_Calib.P2 = (int16_t)((calib_data[9] << 8) | calib_data[8]);
    BMP280_Calib.P3 = (int16_t)((calib_data[11] << 8) | calib_data[10]);
    BMP280_Calib.P4 = (int16_t)((calib_data[13] << 8) | calib_data[12]);
    BMP280_Calib.P5 = (int16_t)((calib_data[15] << 8) | calib_data[14]);
    BMP280_Calib.P6 = (int16_t)((calib_data[17] << 8) | calib_data[16]);
    BMP280_Calib.P7 = (int16_t)((calib_data[19] << 8) | calib_data[18]);
    BMP280_Calib.P8 = (int16_t)((calib_data[21] << 8) | calib_data[20]);
    BMP280_Calib.P9 = (int16_t)((calib_data[23] << 8) | calib_data[22]);
    
    return 0;
}

/**
  * @brief  BMP280温度补偿函数
  * @param  adc_t: 原始温度ADC值
  * @retval 补偿后的温度值 (0.01°C为单位)
  */
static int32_t BMP280_CompensateTemperature(int32_t adc_t)
{
    int32_t var1, var2, T;
    
    var1 = ((adc_t >> 3) - ((int32_t)BMP280_Calib.T1 << 1));
    var2 = (var1 * (int32_t)BMP280_Calib.T2) >> 11;
    var1 = ((adc_t >> 4) - (int32_t)BMP280_Calib.T1) * 
           ((adc_t >> 4) - (int32_t)BMP280_Calib.T1) >> 12;
    var1 = ((var1) * ((int32_t)BMP280_Calib.T3)) >> 14;
    
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    
    return T;
}

/**
  * @brief  BMP280气压补偿函数
  * @param  adc_p: 原始气压ADC值
  * @retval 补偿后的气压值 (Pa)
  */
static uint32_t BMP280_CompensatePressure(int32_t adc_p)
{
    int32_t var1, var2;
    uint32_t press;
    
    var1 = (((int32_t)t_fine) >> 1) - (int32_t)64000;
    var2 = (var1 >> 2) * (var1 >> 2) * ((int32_t)BMP280_Calib.P6) >> 11;
    var2 = var2 + ((var1 * ((int32_t)BMP280_Calib.P5)) << 1);
    var2 = (var2 >> 2) + (((int32_t)BMP280_Calib.P4) << 16);
    var1 = (((BMP280_Calib.P3 * (var1 >> 2) * (var1 >> 2)) >> 13) +
            (((int32_t)BMP280_Calib.P2) * var1)) >> 2;
    var1 = var1 + (((int32_t)BMP280_Calib.P1) << 15) >> 24;
    
    press = 1048576 - adc_p;
    press = (((press << 31) - var2) * 3125) / var1;
    var1 = (((int32_t)BMP280_Calib.P9) * (press >> 13) * (press >> 13)) >> 25;
    var2 = (((int32_t)BMP280_Calib.P8) * press) >> 19;
    
    press = ((press + var1 + var2) >> 8) + (((int32_t)BMP280_Calib.P7) << 4);
    
    return press;
}

/**
  * @brief  初始化BMP280传感器
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_Init(void)
{
    uint8_t chip_id = 0;
    
    /* 验证芯片ID */
    if (BMP280_ReadChipID(&chip_id) != 0) {
        return 1;
    }
    
    if (chip_id != BMP280_CHIP_ID) {
        return 1;
    }
    
    /* 读取校准数据 */
    if (BMP280_ReadCalibData() != 0) {
        return 1;
    }
    
    /* 软复位 */
    BMP280_SoftReset();
    HAL_Delay(10);
    
    /* 设置配置寄存器 (IIR滤波器系数为16) */
    BMP280_WriteReg(BMP280_CONFIG_REG, (BMP280_FILTER_16 << 2));
    
    /* 设置控制测量寄存器 (温度和气压过采样16X, 正常模式) */
    BMP280_WriteReg(BMP280_CTRL_MEAS_REG, 
                    (BMP280_OVERSAMPLE_16X << 5) | 
                    (BMP280_OVERSAMPLE_16X << 2) | 
                    BMP280_MODE_NORMAL);
    
    return 0;
}

/**
  * @brief  读取芯片ID
  * @param  chip_id: 芯片ID指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_ReadChipID(uint8_t *chip_id)
{
    if (chip_id == NULL) {
        return 1;
    }
    
    if (BMP280_ReadReg(BMP280_CHIP_ID_REG, chip_id) != 0) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  设置工作模式
  * @param  mode: 工作模式 (BMP280_MODE_SLEEP/FORCED/NORMAL)
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_SetMode(uint8_t mode)
{
    uint8_t ctrl_meas = 0;
    
    if (BMP280_ReadReg(BMP280_CTRL_MEAS_REG, &ctrl_meas) != 0) {
        return 1;
    }
    
    ctrl_meas = (ctrl_meas & 0xFC) | mode;
    
    if (BMP280_WriteReg(BMP280_CTRL_MEAS_REG, ctrl_meas) != 0) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  设置过采样倍数
  * @param  osrs_t: 温度过采样倍数
  * @param  osrs_p: 气压过采样倍数
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_SetOversample(uint8_t osrs_t, uint8_t osrs_p)
{
    uint8_t ctrl_meas = 0;
    
    if (BMP280_ReadReg(BMP280_CTRL_MEAS_REG, &ctrl_meas) != 0) {
        return 1;
    }
    
    ctrl_meas = (ctrl_meas & 0x03) | (osrs_t << 5) | (osrs_p << 2);
    
    if (BMP280_WriteReg(BMP280_CTRL_MEAS_REG, ctrl_meas) != 0) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  设置IIR滤波器系数
  * @param  filter: 滤波器系数 (0-4)
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_SetFilter(uint8_t filter)
{
    uint8_t config = 0;
    
    if (BMP280_ReadReg(BMP280_CONFIG_REG, &config) != 0) {
        return 1;
    }
    
    config = (config & 0xE3) | (filter << 2);
    
    if (BMP280_WriteReg(BMP280_CONFIG_REG, config) != 0) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  启动强制测量模式
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_StartMeasure(void)
{
    return BMP280_SetMode(BMP280_MODE_FORCED);
}

/**
  * @brief  读取BMP280数据
  * @param  data: 数据结构体指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_ReadData(BMP280_Data_t *data)
{
    uint8_t buffer[6] = {0};
    int32_t adc_t, adc_p;
    int32_t temp_comp;
    uint32_t press_comp;
    
    if (data == NULL) {
        return 1;
    }
    
    /* 读取压力、温度原始数据 */
    if (BMP280_ReadRegs(BMP280_PRESSURE_DATA, buffer, 6) != 0) {
        return 1;
    }
    
    /* 提取气压原始数据 (20位) */
    adc_p = ((int32_t)buffer[0] << 12) | 
            ((int32_t)buffer[1] << 4) | 
            ((int32_t)buffer[2] >> 4);
    
    /* 提取温度原始数据 (20位) */
    adc_t = ((int32_t)buffer[3] << 12) | 
            ((int32_t)buffer[4] << 4) | 
            ((int32_t)buffer[5] >> 4);
    
    /* 温度补偿 */
    temp_comp = BMP280_CompensateTemperature(adc_t);
    data->temperature = (float)temp_comp / 100.0f;
    
    /* 气压补偿 */
    press_comp = BMP280_CompensatePressure(adc_p);
    data->pressure = (float)press_comp / 100.0f;
    
    /* 计算海拔高度 */
    data->altitude = 44330.0f * (1.0f - powf((data->pressure / SEA_LEVEL_PRESSURE), 1.0f / 5.255f));
    
    return 0;
}

/**
  * @brief  获取BMP280温度值
  * @param  temp: 温度值指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_GetTemperature(float *temp)
{
    BMP280_Data_t data;
    
    if (temp == NULL) {
        return 1;
    }
    
    if (BMP280_ReadData(&data) != 0) {
        return 1;
    }
    
    *temp = data.temperature;
    return 0;
}

/**
  * @brief  获取BMP280气压值
  * @param  pressure: 气压值指针 (Pa)
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_GetPressure(float *pressure)
{
    BMP280_Data_t data;
    
    if (pressure == NULL) {
        return 1;
    }
    
    if (BMP280_ReadData(&data) != 0) {
        return 1;
    }
    
    *pressure = data.pressure;
    return 0;
}

/**
  * @brief  获取BMP280海拔高度
  * @param  altitude: 海拔高度指针 (m)
  * @retval 0: 成功, 1: 失败
  */
uint8_t BMP280_GetAltitude(float *altitude)
{
    BMP280_Data_t data;
    
    if (altitude == NULL) {
        return 1;
    }
    
    if (BMP280_ReadData(&data) != 0) {
        return 1;
    }
    
    *altitude = data.altitude;
    return 0;
}

/**
  * @brief  软复位BMP280
  * @param  无
  * @retval 无
  */
void BMP280_SoftReset(void)
{
    BMP280_WriteReg(BMP280_RESET_REG, 0xB6);
}
