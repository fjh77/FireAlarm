/**
 * @file    dht11.h
 * @brief   DHT11 温湿度传感器驱动（单总线）
 * @note    数据线需外接 4.7k~10k 上拉到 3.3V
 */
#ifndef __DHT11_H
#define __DHT11_H

#include "main.h"

/* 返回值定义：0 表示成功，其余为具体错误，便于上位机定位问题 */
typedef enum {
    DHT11_OK        = 0,   /* 读取成功 */
    DHT11_TIMEOUT   = 1,   /* 等待电平超时 */
    DHT11_NO_RESP   = 2,   /* 从机无应答（接线/上拉问题） */
    DHT11_BIT_ERR   = 3,   /* 位传输错误 */
    DHT11_CHECK_ERR = 4    /* 校验和不匹配 */
} dht11_err_t;

/* 一次读出的原始数据（DHT11 小数位恒为 0） */
typedef struct {
    uint8_t humi_int;   /* 湿度整数部分 %RH */
    uint8_t humi_dec;   /* 湿度小数部分 */
    uint8_t temp_int;   /* 温度整数部分 ℃ */
    uint8_t temp_dec;   /* 温度小数部分 */
} dht11_data_t;

void    DHT11_Init(void);
uint8_t DHT11_Read(dht11_data_t *d);

#endif /* __DHT11_H */
