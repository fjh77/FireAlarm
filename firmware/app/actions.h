/**
 * @file    actions.h
 * @brief   报警判定、执行器联动、阈值管理
 */
#ifndef __ACTIONS_H
#define __ACTIONS_H

#include "main.h"

/* 继电器有效电平：本项目模块为高电平吸合 */
#define RELAY_ACTIVE_LEVEL   1

typedef struct {
    int temp;   /* ℃ */
    int humi;   /* %RH */
} sensor_data_t;

/* ---- 阈值（可由按键或云端修改，掉电保存到 Flash） ---- */
extern volatile int   g_temp_high;   /* 温度上限，默认 28℃ */
extern volatile int   g_humi_low;    /* 湿度下限，默认 30%RH */
extern volatile float g_mq2_high;    /* 烟雾阈值，默认 2.0V */

/* ---- 实时状态（供 UI 与云端上报使用） ---- */
extern volatile sensor_data_t g_sensor;
extern volatile uint8_t g_alarm_th, g_alarm_mq2, g_alarm_fire;
extern volatile uint8_t g_led1, g_led2;
extern volatile uint8_t g_relay1, g_relay2;

void    Actions_Init(void);
void    Alarm_Update(int temp, int humi);
void    Relay_Set(uint8_t idx, uint8_t on);
void    Relay_Manual(uint8_t idx, uint8_t on);
void    Buzzer_Mute(void);
void    Threshold_Step(uint8_t idx, int8_t dir);

#endif /* __ACTIONS_H */
