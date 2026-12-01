/**
 * @file    mq2.c
 * @brief   MQ-2 驱动：ADC1 + DMA 连续转换，主循环随时取最新值
 *
 * 为什么用 DMA 而不是每次 HAL_ADC_PollForConversion：
 *   DMA 循环模式让 ADC 在后台一直刷新缓冲区，业务代码直接读全局变量即可，
 *   不占用 CPU、也不会因为任务调度而漏采样。
 */
#include "mq2.h"
#include "adc.h"          /* hadc1，由 CubeMX 生成 */

volatile uint16_t adc_val[1];   /* DMA 目标缓冲区，12bit 右对齐 */

uint8_t MQ2_Init(void)
{
    /* 启动 DMA 传输后 ADC 进入连续转换，此后无需再干预 */
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_val, 1) != HAL_OK)
        return 1;
    return 0;
}

uint16_t MQ2_GetRaw(void)
{
    return adc_val[0];
}

/**
 * @brief  ADC 值 → 电压
 * @note   3.3f 为标称 VDDA。若要求高精度，用万用表实测 VDDA 后代
 *         （F103 实际常在 3.28~3.32V，带来约 0.6% 系统误差）。
 */
float MQ2_GetVoltage(void)
{
    return (float)adc_val[0] * 3.3f / 4095.0f;
}
