/**
 * @file    dht11.c
 * @brief   DHT11 驱动实现
 *
 * 设计要点：
 *   1. 微秒延时用 Cortex-M3 内核自带的 DWT 周期计数器，不用 HAL_Delay
 *      （HAL_Delay 最小 1ms，且会被 FreeRTOS 调度打断）。
 *   2. 关键时序段关中断，读完立刻恢复，避免 40us 采样点被推后。
 *   3. 每条 return 路径都必须 __enable_irq()，否则整机再也进不了中断。
 */
#include "dht11.h"

/* 数据线：PA7，配置为开漏输出（写 1 = 释放总线，可读回从机电平） */
#define DHT11_PORT   GPIOA
#define DHT11_PIN    GPIO_PIN_7

#define DHT11_OUT_LOW()   HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET)
#define DHT11_OUT_HIGH()  HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET)
#define DHT11_READ()      HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN)

/* ---------------- DWT 微秒级延时 ---------------- */

static void dht_delay_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  /* 使能跟踪单元 */
    DWT->CYCCNT = 0;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;            /* 启动周期计数 */
}

static void dht_delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);   /* 72MHz → 72 个周期/µs */
    while ((DWT->CYCCNT - start) < ticks) { }
}

/**
 * @brief  等待数据线变为指定电平
 * @param  level       期望电平
 * @param  timeout_us  超时时间（µs）
 * @retval 1 = 已到期望电平，0 = 超时
 */
static uint8_t dht_wait_level(GPIO_PinState level, uint32_t timeout_us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = timeout_us * (SystemCoreClock / 1000000U);
    while (DHT11_READ() != level) {
        if ((DWT->CYCCNT - start) >= ticks) return 0;
    }
    return 1;
}

/* ---------------- 对外接口 ---------------- */

void DHT11_Init(void)
{
    dht_delay_init();
    DHT11_OUT_HIGH();      /* 总线空闲为高 */
    HAL_Delay(1000);       /* 手册要求上电后 1s 越过不稳定状态 */
}

/**
 * @brief  读一个字节（8 bit，高位先出）
 * @note   判 0/1 的方法：高电平开始后延时 40us 采样，
 *         仍为高 → 该位为 1（高电平总长 70us）；
 *         已变低 → 该位为 0（高电平总长 26~28us）。
 */
static uint8_t dht_read_byte(uint8_t *byte)
{
    uint8_t i;
    *byte = 0;
    for (i = 0; i < 8; i++)
    {
        if (!dht_wait_level(GPIO_PIN_RESET, 150)) return 0;   /* 等 50us 低电平 */
        if (!dht_wait_level(GPIO_PIN_SET,   150)) return 0;   /* 等高电平起点 */
        dht_delay_us(40);                                     /* 越过 40us 采样点 */
        *byte = (uint8_t)((*byte << 1) | (DHT11_READ() == GPIO_PIN_SET ? 1 : 0));
    }
    return 1;
}

uint8_t DHT11_Read(dht11_data_t *d)
{
    uint8_t buf[5];
    uint8_t i;

    if (d == NULL) return DHT11_TIMEOUT;

    /* 1) 起始信号：拉低 >18ms（这段可以用 HAL_Delay，不怕调度） */
    DHT11_OUT_LOW();
    HAL_Delay(20);

    /* 2) 释放总线，进入精确时序段，全程关中断 */
    __disable_irq();
    DHT11_OUT_HIGH();
    dht_delay_us(30);                                  /* 主机释放 20~40us */

    /* 3) 等从机应答：80us 低 + 80us 高 */
    if (!dht_wait_level(GPIO_PIN_RESET, 200)) { __enable_irq(); return DHT11_NO_RESP; }
    if (!dht_wait_level(GPIO_PIN_SET,   200)) { __enable_irq(); return DHT11_TIMEOUT; }

    /* 4) 连续读 40 bit：湿度整数/小数、温度整数/小数、校验和 */
    for (i = 0; i < 5; i++)
    {
        if (!dht_read_byte(&buf[i])) { __enable_irq(); return DHT11_BIT_ERR; }
    }
    __enable_irq();

    /* 5) 校验：前 4 字节求和取低 8 位，应等于第 5 字节 */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
        return DHT11_CHECK_ERR;

    d->humi_int = buf[0];
    d->humi_dec = buf[1];
    d->temp_int = buf[2];
    d->temp_dec = buf[3];
    return DHT11_OK;
}
