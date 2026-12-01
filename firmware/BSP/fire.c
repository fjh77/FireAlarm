/**
 * @file    fire.c
 * @brief   红外火焰传感器驱动
 *
 * 模块内部是「近红外光电二极管 + LM393 比较器」，检测到火焰时 DO 输出低电平。
 * 因此这里要取反，让上层得到「1 = 有火」的直观语义。
 */
#include "fire.h"

#define FIRE_PORT   GPIOA
#define FIRE_PIN    GPIO_PIN_3

uint8_t Fire_GetState(void)
{
    if (HAL_GPIO_ReadPin(FIRE_PORT, FIRE_PIN) == GPIO_PIN_RESET)
        return 1;   /* 低电平 → 有火焰 */
    return 0;       /* 高电平 → 无火焰 */
}
