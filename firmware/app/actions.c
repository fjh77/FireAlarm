/**
 * @file    actions.c
 * @brief   系统的「大脑」：采样值进，执行器动作出
 *
 * 判定原则（三条，缺一不可）：
 *   1. 烟雾必须连续 3 次超阈值才认定，滤掉瞬时干扰；
 *   2. 手动操作过的继电器进入「手动模式」，自动逻辑不再抢控制权；
 *   3. 静音只关蜂鸣器，不影响指示灯与报警状态。
 */
#include "actions.h"
#include "mq2.h"
#include "fire.h"
#include "cfg.h"

/* ---------------- 全局状态 ---------------- */

volatile int   g_temp_high = 28;
volatile int   g_humi_low  = 30;
volatile float g_mq2_high  = 2.0f;

volatile uint8_t g_alarm_th = 0, g_alarm_mq2 = 0, g_alarm_fire = 0;
volatile uint8_t g_buzzer_mute = 0;
volatile uint8_t g_relay_manual[3] = {0, 0, 0};
volatile uint8_t g_relay1 = 0, g_relay2 = 0;
volatile uint8_t g_led1 = 0, g_led2 = 0;
volatile sensor_data_t g_sensor = {0, 0};

/* 状态发生变化时置 1，网络任务看到后立即上报（不必等 5s 周期） */
volatile uint8_t g_report_now = 0;

#define MQ2_ALARM_TIMES   3     /* 连续 3 次超阈值 ≈ 6s，才判定烟雾报警 */

static uint8_t mq2_over_cnt = 0;

/* ---------------- 初始化 ---------------- */

void Actions_Init(void)
{
    Relay_Set(1, 0);            /* 上电先断开，避免误动作 */
    Relay_Set(2, 0);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);   /* LED1 */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);   /* LED2 */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET);  /* 蜂鸣器 */
    Cfg_Load();                 /* 从 Flash 恢复上次的阈值 */
}

/* ---------------- 执行器 ---------------- */

void Relay_Set(uint8_t idx, uint8_t on)
{
    GPIO_TypeDef *port;
    uint16_t      pin;
    uint8_t       nv = on ? 1 : 0;

    if (idx == 1) { port = GPIOA; pin = GPIO_PIN_15; }   /* 排风扇 */
    else          { port = GPIOA; pin = GPIO_PIN_12; }   /* 喷淋泵 */

    HAL_GPIO_WritePin(port, pin,
                      (on == RELAY_ACTIVE_LEVEL) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* 状态变化 → 通知网络任务立刻上报 */
    if (idx == 1) { if (g_relay1 != nv) { g_relay1 = nv; g_report_now = 1; } }
    else          { if (g_relay2 != nv) { g_relay2 = nv; g_report_now = 1; } }
}

/* ---------------- 核心判定 ---------------- */

void Alarm_Update(int temp, int humi)
{
    static uint8_t prev_alarm = 0;
    uint8_t alarm_th, alarm_mq2, alarm_fire, beep, now_alarm;

    /* ① 温湿度：温度超上限 或 湿度低于下限 */
    alarm_th = (temp > g_temp_high) || (humi < g_humi_low);

    /* ② 烟雾：连续 N 次超阈值才认定；计数器封顶 250 防止 uint8_t 回绕 */
    if (MQ2_GetVoltage() > g_mq2_high) {
        if (mq2_over_cnt < 250) mq2_over_cnt++;
    } else {
        mq2_over_cnt = 0;
    }
    alarm_mq2 = (mq2_over_cnt >= MQ2_ALARM_TIMES);

    /* ③ 火焰：硬件已完成比较，直接取数字量 */
    alarm_fire = Fire_GetState();

    /* 指示灯 */
    g_led1 = alarm_th  ? 1 : 0;
    g_led2 = alarm_mq2 ? 1 : 0;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,  g_led1 ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4,  g_led2 ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* 对外状态 */
    g_alarm_th   = alarm_th;
    g_alarm_mq2  = alarm_mq2;
    g_alarm_fire = alarm_fire;

    now_alarm = (alarm_th || alarm_mq2 || alarm_fire) ? 1 : 0;

    /* 报警全部解除 → 自动解除静音，并把手动模式交还自动逻辑 */
    if (!now_alarm) g_buzzer_mute = 0;
    if (prev_alarm && !now_alarm) {
        g_relay_manual[1] = 0;
        g_relay_manual[2] = 0;
    }
    prev_alarm = now_alarm;

    /* 蜂鸣器：只受静音标志控制，不影响指示灯 */
    beep = now_alarm && !g_buzzer_mute;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, beep ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* 执行器联动：手动模式下不干预 */
    if (!g_relay_manual[1]) Relay_Set(1, (alarm_mq2 || alarm_th) ? 1 : 0);
    if (!g_relay_manual[2]) Relay_Set(2, alarm_fire ? 1 : 0);
}

/* ---------------- 对外操作 ---------------- */

void Buzzer_Mute(void) { g_buzzer_mute = 1; }

void Relay_Manual(uint8_t idx, uint8_t on)
{
    if (idx < 1 || idx > 2) return;
    g_relay_manual[idx] = 1;      /* 进入手动模式，自动逻辑让位 */
    Relay_Set(idx, on);
}

/**
 * @brief  按键调节阈值
 * @param  idx  0=温度(10~50) 1=湿度(10~90) 2=烟雾(1.7~2.2V，步进 0.1)
 */
void Threshold_Step(uint8_t idx, int8_t dir)
{
    if (idx == 0) {
        g_temp_high += dir;
        if (g_temp_high > 50) g_temp_high = 10;
        if (g_temp_high < 10) g_temp_high = 50;
    } else if (idx == 1) {
        g_humi_low += dir;
        if (g_humi_low > 90) g_humi_low = 10;
        if (g_humi_low < 10) g_humi_low = 90;
    } else {
        int v = (int)(g_mq2_high * 10 + 0.5f) + dir;   /* 用整数运算避免浮点误差累积 */
        if (v > 22) v = 17;
        if (v < 17) v = 22;
        g_mq2_high = v / 10.0f;
    }
    Cfg_MarkDirty();      /* 只置脏标志，2 秒后统一写 Flash */
}
