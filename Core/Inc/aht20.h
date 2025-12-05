#ifndef __AHT20_H__
#define __AHT20_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "i2c.h"

/* AHT20 I2C地址 */
#define AHT20_I2C_ADDR          0x38

/* AHT20 命令定义 */
#define AHT20_INIT_CMD          0xBE        /* 初始化命令 */
#define AHT20_MEASURE_CMD       0xAC        /* 测量命令 */
#define AHT20_SOFTRESET_CMD     0xBA        /* 软复位命令 */

/* 状态定义 */
typedef struct {
    float temperature;      /* 温度值 */
    float humidity;         /* 湿度值 */
    uint8_t status;         /* 设备状态 */
    uint8_t crc;           /* CRC校验值 */
} AHT20_Data_t;

/* 函数声明 */
uint8_t AHT20_Init(void);
uint8_t AHT20_StartMeasure(void);
uint8_t AHT20_ReadData(AHT20_Data_t *data);
uint8_t AHT20_GetTemperature(float *temp);
uint8_t AHT20_GetHumidity(float *humidity);
void AHT20_Reset(void);

#ifdef __cplusplus
}
#endif

#endif /* __AHT20_H__ */
