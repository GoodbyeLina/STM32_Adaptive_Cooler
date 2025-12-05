/**
  ******************************************************************************
  * @file    bsp_led.c
  * @author  fire
  * @version V1.0
  * @date    2017-xx-xx
  * @brief   LED应用函数接口
  ******************************************************************************
  * @attention
  *
  * 实验平台:野火  STM32 F407 开发板  
  * 论坛    :http://www.firebbs.cn
  * 商城    :http://firestm32.taobao.com
  *
  ******************************************************************************
  */
  
#include "bsp_led.h"   

 /**
  * @brief  初始化控制LED的IO
  * @param  无
  * @retval 无
  */
void LED_GPIO_Config(void)
{		
		
    /*声明一个GPIO_InitTypeDef结构体的变量*/
    GPIO_InitTypeDef  GPIO_InitStruct;

    /*开启LED相关的GPIO时钟*/
    LED1_GPIO_CLK_ENABLE();
    LED2_GPIO_CLK_ENABLE();
    LED3_GPIO_CLK_ENABLE();

    /*选择要配置的GPIO端口*/															   
    GPIO_InitStruct.Pin = LED1_PIN;	

    /*配置输出管脚的模式为推挽输出*/
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;  

    /*配置上拉为上拉模式*/
    GPIO_InitStruct.Pull  = GPIO_PULLUP;

    /*配置输出速度为高速 */   
    GPIO_InitStruct.Speed = GPIO_SPEED_HIGH; 

    /*调用初始化函数使用配置好的GPIO_InitStruct初始化GPIO*/
    HAL_GPIO_Init(LED1_GPIO_PORT, &GPIO_InitStruct);	

    /*选择要配置的GPIO端口*/															   
    GPIO_InitStruct.Pin = LED2_PIN;	
    HAL_GPIO_Init(LED2_GPIO_PORT, &GPIO_InitStruct);	

    /*选择要配置的GPIO端口*/															   
    GPIO_InitStruct.Pin = LED3_PIN;	
    HAL_GPIO_Init(LED3_GPIO_PORT, &GPIO_InitStruct);	


    /*关闭RGB灯*/
    LED_RGBOFF;


}
/*********************************************END OF FILE**********************/
