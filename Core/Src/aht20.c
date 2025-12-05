/**
  ******************************************************************************
  * @file    aht20.c
  * @author  STM32
  * @version V1.0
  * @date    2025-xx-xx
  * @brief   AHT20温湿度传感器驱动代码
  ******************************************************************************
  * @attention
  *
  * AHT20 通过 I2C 总线与 STM32 通讯
  * I2C地址: 0x38 (7位地址)
  *
  ******************************************************************************
  */

#include "aht20.h"
#include <math.h>

static uint8_t AHT20_Buffer[6] = {0};    /* 读取数据缓冲区 */

/**
  * @brief  AHT20 CRC8校验函数
  * @param  data: 数据缓冲区
  * @param  length: 数据长度
  * @retval 校验值
  */
static uint8_t AHT20_CRC8(uint8_t *data, uint8_t length)
{
    uint8_t crc = 0xFF;
    uint8_t i, j;
    
    for (i = 0; i < length; i++) {
        crc ^= data[i];
        for (j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc = crc << 1;
            }
        }
    }
    return crc;
}

/**
  * @brief  初始化AHT20传感器
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t AHT20_Init(void)
{
    uint8_t cmd[2] = {AHT20_INIT_CMD, 0x08};
    uint8_t status = 0;
    uint32_t timeout = 0;
    
    /* 发送初始化命令 */
    if (HAL_I2C_Master_Transmit(&hi2c1, (AHT20_I2C_ADDR << 1), cmd, 2, 1000) != HAL_OK) {
        return 1;
    }
    
    /* 等待初始化完成 (最多100ms) */
    HAL_Delay(10);
    timeout = 10;
    while (timeout--) {
        if (HAL_I2C_Master_Receive(&hi2c1, (AHT20_I2C_ADDR << 1), &status, 1, 100) == HAL_OK) {
            if (status & 0x08) {  /* 检查初始化完成位 */
                return 0;
            }
        }
        HAL_Delay(10);
    }
    
    return 1;  /* 初始化失败 */
}

/**
  * @brief  启动AHT20测量
  * @param  无
  * @retval 0: 成功, 1: 失败
  */
uint8_t AHT20_StartMeasure(void)
{
    uint8_t cmd[3] = {AHT20_MEASURE_CMD, 0x33, 0x00};
    
    if (HAL_I2C_Master_Transmit(&hi2c1, (AHT20_I2C_ADDR << 1), cmd, 3, 1000) != HAL_OK) {
        return 1;
    }
    
    return 0;
}

/**
  * @brief  读取AHT20数据
  * @param  data: 数据结构体指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t AHT20_ReadData(AHT20_Data_t *data)
{
    uint8_t i = 0;
    uint32_t raw_humidity = 0;
    uint32_t raw_temperature = 0;
    
    if (data == NULL) {
        return 1;
    }
    
    /* 启动测量 */
    if (AHT20_StartMeasure() != 0) {
        return 1;
    }
    
    /* 等待测量完成 (最多80ms) */
    HAL_Delay(80);
    
    /* 读取6字节数据 */
    if (HAL_I2C_Master_Receive(&hi2c1, (AHT20_I2C_ADDR << 1), AHT20_Buffer, 6, 1000) != HAL_OK) {
        return 1;
    }
    
    /* 检查数据有效性 */
    if ((AHT20_Buffer[0] & 0x80) != 0) {
        /* 数据未就绪 */
        return 1;
    }
    
    /* 提取状态和CRC */
    data->status = AHT20_Buffer[0];
    data->crc = AHT20_Buffer[5];
    
    /* 验证CRC校验 */
    if (AHT20_CRC8(&AHT20_Buffer[0], 5) != data->crc) {
        return 1;  /* CRC校验失败 */
    }
    
    /* 提取湿度数据 (20位) */
    raw_humidity = ((uint32_t)AHT20_Buffer[1] << 12) | 
                   ((uint32_t)AHT20_Buffer[2] << 4) | 
                   ((uint32_t)AHT20_Buffer[3] >> 4);
    
    /* 提取温度数据 (20位) */
    raw_temperature = (((uint32_t)AHT20_Buffer[3] & 0x0F) << 16) | 
                      ((uint32_t)AHT20_Buffer[4] << 8) | 
                      (uint32_t)AHT20_Buffer[5];
    
    /* 转换为实际值 */
    data->humidity = (float)raw_humidity / 1048576.0f * 100.0f;
    data->temperature = ((float)raw_temperature / 1048576.0f * 200.0f) - 50.0f;
    
    return 0;
}

/**
  * @brief  获取AHT20温度值
  * @param  temp: 温度值指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t AHT20_GetTemperature(float *temp)
{
    AHT20_Data_t data;
    
    if (temp == NULL) {
        return 1;
    }
    
    if (AHT20_ReadData(&data) != 0) {
        return 1;
    }
    
    *temp = data.temperature;
    return 0;
}

/**
  * @brief  获取AHT20湿度值
  * @param  humidity: 湿度值指针
  * @retval 0: 成功, 1: 失败
  */
uint8_t AHT20_GetHumidity(float *humidity)
{
    AHT20_Data_t data;
    
    if (humidity == NULL) {
        return 1;
    }
    
    if (AHT20_ReadData(&data) != 0) {
        return 1;
    }
    
    *humidity = data.humidity;
    return 0;
}

/**
  * @brief  软复位AHT20
  * @param  无
  * @retval 无
  */
void AHT20_Reset(void)
{
    uint8_t cmd = AHT20_SOFTRESET_CMD;
    HAL_I2C_Master_Transmit(&hi2c1, (AHT20_I2C_ADDR << 1), &cmd, 1, 1000);
    HAL_Delay(20);
}
