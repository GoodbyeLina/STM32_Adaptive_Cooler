#ifndef __BMP280_H__
#define __BMP280_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "i2c.h"
#include <stdint.h>

/* BMP280 I2C地址 */
#define BMP280_I2C_ADDR_LOW     0x76        /* SDO = 0 */
#define BMP280_I2C_ADDR_HIGH    0x77        /* SDO = 1 */
#define BMP280_I2C_ADDR         BMP280_I2C_ADDR_LOW

/* BMP280 寄存器定义 */
#define BMP280_CHIP_ID_REG      0xD8
#define BMP280_RESET_REG        0xE0
#define BMP280_STATUS_REG       0xF3
#define BMP280_CTRL_MEAS_REG    0xF4
#define BMP280_CONFIG_REG       0xF5
#define BMP280_CALIB_DATA_REG   0x88
#define BMP280_PRESSURE_DATA    0xF7
#define BMP280_TEMP_DATA        0xFA

/* BMP280 芯片ID */
#define BMP280_CHIP_ID          0x58

/* 工作模式定义 */
#define BMP280_MODE_SLEEP       0x00
#define BMP280_MODE_FORCED      0x01
#define BMP280_MODE_NORMAL      0x03

/* 过采样倍数定义 */
#define BMP280_OVERSAMPLE_SKIP  0x00
#define BMP280_OVERSAMPLE_1X    0x01
#define BMP280_OVERSAMPLE_2X    0x02
#define BMP280_OVERSAMPLE_4X    0x03
#define BMP280_OVERSAMPLE_8X    0x04
#define BMP280_OVERSAMPLE_16X   0x05

/* 滤波器系数定义 */
#define BMP280_FILTER_OFF       0x00
#define BMP280_FILTER_2         0x01
#define BMP280_FILTER_4         0x02
#define BMP280_FILTER_8         0x03
#define BMP280_FILTER_16        0x04

/* 标准气压常数 */
#define SEA_LEVEL_PRESSURE      101325

/* BMP280校准数据结构体 */
typedef struct {
    uint16_t T1;
    int16_t  T2;
    int16_t  T3;
    uint16_t P1;
    int16_t  P2;
    int16_t  P3;
    int16_t  P4;
    int16_t  P5;
    int16_t  P6;
    int16_t  P7;
    int16_t  P8;
    int16_t  P9;
} BMP280_Calib_t;

/* BMP280数据结构体 */
typedef struct {
    float temperature;      /* 温度值 (°C) */
    float pressure;         /* 大气压力 (Pa) */
    float altitude;         /* 海拔高度 (m) */
} BMP280_Data_t;

/* 函数声明 */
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

#ifdef __cplusplus
}
#endif

#endif /* __BMP280_H__ */
