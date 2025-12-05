/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"
#include "bsp_led.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "aht20.h"
#include "bmp280.h"
#include "fan_ctrl.h"
#include "servo_ctrl.h"
#include "ptc_heater.h"
#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* 重定向 printf 到 USART2 */
int fputc(int ch, FILE *f)
{
    uint8_t c = ch;
    HAL_UART_Transmit(&huart2, &c, 1, 1000);
    return ch;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  
  /* 初始化LED */
  LED_GPIO_Config();
  
  /* 初始化风扇驱动 */
  if (FAN_Init() == 0) {
      printf("Fan controller initialized successfully\r\n");
  } else {
      printf("Fan controller initialization failed\r\n");
  }
  
  /* 设置风扇自动模式阈值 */
  FAN_SetAutoThreshold(40.0f, 30.0f);  /* 40°C启动，30°C停止 */
  FAN_SetMode(FAN_MODE_AUTO);          /* 设置为自动模式 */
  
  /* 初始化舵机驱动 */
  if (SERVO_Init() == 0) {
      printf("Servo controller initialized successfully\r\n");
  } else {
      printf("Servo controller initialization failed\r\n");
  }
  
  /* 设置舵机自动模式 */
  SERVO_SetMode(SERVO_MODE_AUTO_TEMP);
  SERVO_SetAutoThreshold(38.0f, 28.0f);  /* 38°C打开窗户，28°C关闭窗户 */
  
  /* 初始化PTC加热片驱动 */
  if (PTC_Init() == 0) {
      printf("PTC heater controller initialized successfully\r\n");
  } else {
      printf("PTC heater controller initialization failed\r\n");
  }
  
  /* 设置PTC自动模式（目标温度35°C，超温报警50°C） */
  PTC_SetMode(PTC_MODE_AUTO_TEMP);
  PTC_SetTargetTemp(35.0f);
  PTC_SetAlarmTemp(50.0f);
  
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

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    static uint32_t last_time = 0;
    static uint32_t pwm_counter = 0;
    uint32_t current_time = HAL_GetTick();
    
    /* 每2秒读取一次传感器数据和自动调节风扇 */
    if (current_time - last_time >= 2000) {
        last_time = current_time;
        
        float temperature_aht20 = 0.0f;
        float humidity = 0.0f;
        float temperature_bmp280 = 0.0f;
        float pressure = 0.0f;
        float altitude = 0.0f;
        
        /* 读取AHT20数据 */
        if (AHT20_GetTemperature(&temperature_aht20) == 0) {
            AHT20_GetHumidity(&humidity);
            printf("AHT20 - Temp: %.2f°C, Humidity: %.2f%%\r\n", temperature_aht20, humidity);
            LED1_ON;
        } else {
            printf("AHT20 read failed\r\n");
            LED1_OFF;
        }
        
        /* 读取BMP280数据 */
        if (BMP280_GetTemperature(&temperature_bmp280) == 0) {
            BMP280_GetPressure(&pressure);
            BMP280_GetAltitude(&altitude);
            printf("BMP280 - Temp: %.2f°C, Pressure: %.2f hPa, Altitude: %.2f m\r\n", 
                   temperature_bmp280, pressure / 100.0f, altitude);
            LED2_ON;
        } else {
            printf("BMP280 read failed\r\n");
            LED2_OFF;
        }
        
        /* 自动控制风扇 - 使用AHT20温度数据 */
        if (FAN_GetMode() == FAN_MODE_AUTO) {
            FAN_AutoControl(temperature_aht20);
            printf("Fan Speed: %d%% (Auto Mode)\r\n", FAN_GetSpeed());
        } else if (FAN_GetMode() == FAN_MODE_MANUAL) {
            printf("Fan Speed: %d%% (Manual Mode)\r\n", FAN_GetSpeed());
        }
        
        /* 自动控制舵机窗户开关 */
        if (SERVO_GetMode() == SERVO_MODE_AUTO_TEMP) {
            SERVO_AutoControl(temperature_aht20);
            if (SERVO_IsMoving()) {
                printf("Servo Position: %d° (Moving)...\r\n", SERVO_GetPosition());
            } else {
                printf("Servo Position: %d° (Stopped)\r\n", SERVO_GetPosition());
            }
        } else if (SERVO_GetMode() == SERVO_MODE_MANUAL) {
            printf("Servo Position: %d° (Manual Mode)\r\n", SERVO_GetPosition());
        }
        
        /* 自动控制PTC加热片 */
        if (PTC_GetMode() == PTC_MODE_AUTO_TEMP) {
            PTC_AutoControl(temperature_aht20);
            PTC_Config_t ptc_status;
            PTC_GetConfig(&ptc_status);
            
            if (PTC_IsAlarmed()) {
                printf("\r\n*** PTC TEMPERATURE ALARM! ***\r\n");
                printf("Current Temp: %.2f°C (Alarm Limit: %.2f°C)\r\n", 
                       ptc_status.current_temp, ptc_status.alarm_temp);
                printf("PTC Heating: OFF (Safety Protection)\r\n");
                LED1_OFF;  /* 关闭红灯表示报警 */
                LED_B_ON;  /* 蓝灯表示报警状态 */
            } else {
                printf("PTC Duty: %d%%, Temp: %.2f°C (Target: %.2f°C)\r\n", 
                       ptc_status.duty_cycle, ptc_status.current_temp, ptc_status.target_temp);
                LED_B_OFF;  /* 关闭蓝灯 */
            }
        }
        
        printf("\r\n");
    }
    
    /* PWM处理 - 每100微秒调用一次（或使用定时器中断） */
    /* 注意：这是一个软件PWM实现，精度依赖于循环速度 */
    pwm_counter++;
    if (pwm_counter >= 1) {  /* 每1ms调用一次 */
        FAN_PWM_ProcessFast();
        SERVO_PWM_Process();  /* 舵机PWM处理 */
        pwm_counter = 0;
    }
    
    /* 闪烁蓝灯表示程序正在运行 */
    HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin);
    HAL_Delay(500);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
