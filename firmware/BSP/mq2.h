/**
 * @file    mq2.h
 * @brief   MQ-2 烟雾/可燃气体传感器驱动（ADC1_IN1 / PA1）
 * @note    模块需 5V 供电（内部加热丝约 150mA）
 */
#ifndef __MQ2_H
#define __MQ2_H

#include "main.h"

uint8_t  MQ2_Init(void);         /* 0 = 成功 */
uint16_t MQ2_GetRaw(void);       /* 原始 ADC 值 0~4095 */
float    MQ2_GetVoltage(void);   /* 换算成电压 0~3.3V */

#endif /* __MQ2_H */
