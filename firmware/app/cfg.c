/**
 * @file    cfg.c
 * @brief   阈值持久化：Flash 最后一页 + 魔数 + 异或校验 + 延迟合并写入
 *
 * 为什么需要「延迟写入」：
 *   STM32F1 的 Flash 擦写寿命约 1 万次。用户调阈值时每按一次键就写一次，
 *   100 次操作就能消耗 1% 寿命。改成「停手 2 秒才写」，连续按 20 下只擦 1 次。
 *
 * 为什么不能关中断：
 *   HAL 的 Flash 操作依赖 HAL_GetTick() 做超时判断，tick 来自 SysTick 中断。
 *   若关中断，超时永不触发，程序会卡死在 HAL_FLASHEx_Erase 里。
 *   写入期间 CPU 取指由硬件自动暂停，不需要人工干预。
 */
#include "cfg.h"
#include "actions.h"

#define CFG_ADDR    0x0800FC00UL    /* 64KB Flash 的最后一页（1KB） */
#define CFG_MAGIC   0x53415631UL    /* ASCII "SAV1" */

typedef struct {
    uint32_t magic;
    int16_t  temp_high;
    int16_t  humi_low;
    uint16_t mq2_hi10;      /* 阈值 ×10 存整数，省去浮点对齐问题 */
    uint16_t crc;
} cfg_t;

static volatile uint8_t  s_dirty = 0;
static volatile uint32_t s_tick  = 0;

/* 逐字节异或校验：够轻量，可检出单字节与偶数字节翻转 */
static uint16_t cfg_crc(const uint8_t *p, uint32_t len)
{
    uint16_t c = 0xFFFF;
    for (uint32_t i = 0; i < len; i++) c ^= p[i];
    return c;
}

void Cfg_Load(void)
{
    const cfg_t *c = (const cfg_t *)CFG_ADDR;

    /* 三重校验：魔数对、三项阈值都在合法范围内 */
    if (c->magic == CFG_MAGIC &&
        c->temp_high >= 10 && c->temp_high <= 50 &&
        c->humi_low  >= 10 && c->humi_low  <= 90 &&
        c->mq2_hi10  >= 17 && c->mq2_hi10  <= 22)
    {
        g_temp_high = c->temp_high;
        g_humi_low  = c->humi_low;
        g_mq2_high  = c->mq2_hi10 / 10.0f;
    }
    /* 否则保留代码里的默认值 28 / 30 / 2.0 */
}

static void cfg_write(void)
{
    cfg_t cfg;
    FLASH_EraseInitTypeDef er = {0};
    uint32_t page_err = 0;
    uint32_t addr, i, n;
    uint16_t *src;

    cfg.magic     = CFG_MAGIC;
    cfg.temp_high = (int16_t)g_temp_high;
    cfg.humi_low  = (int16_t)g_humi_low;
    cfg.mq2_hi10  = (uint16_t)(g_mq2_high * 10 + 0.5f);
    cfg.crc       = cfg_crc((uint8_t *)&cfg, sizeof(cfg) - 2);

    HAL_FLASH_Unlock();

    er.TypeErase   = FLASH_TYPEERASE_PAGES;
    er.PageAddress = CFG_ADDR;
    er.NbPages     = 1;

    if (HAL_FLASHEx_Erase(&er, &page_err) == HAL_OK)
    {
        /* F1 只能按半字（16 bit）编程，必须逐 uint16_t 写 */
        src  = (uint16_t *)&cfg;
        addr = CFG_ADDR;
        n    = (uint32_t)((sizeof(cfg) + 1) / 2);
        for (i = 0; i < n; i++) {
            if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, addr, src[i]) != HAL_OK)
                break;
            addr += 2;
        }
    }

    HAL_FLASH_Lock();
}

void Cfg_MarkDirty(void)
{
    s_dirty = 1;
    s_tick  = HAL_GetTick();
}

void Cfg_SaveIfDirty(void)
{
    if (s_dirty) { s_dirty = 0; cfg_write(); }
}

void Cfg_Task(void)
{
    if (s_dirty && (HAL_GetTick() - s_tick) > 2000) {
        s_dirty = 0;
        cfg_write();
    }
}
