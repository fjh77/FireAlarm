/**
 * @file    fire.h
 * @brief   红外火焰传感器驱动（YX55694，DO 接 PA3）
 */
#ifndef __FIRE_H
#define __FIRE_H

#include "main.h"

uint8_t Fire_GetState(void);   /* 1 = 检测到火焰，0 = 正常 */

#endif /* __FIRE_H */
