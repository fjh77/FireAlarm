/**
 * @file    cfg.h
 * @brief   阈值掉电保存（存于 Flash 最后一页）
 */
#ifndef __CFG_H
#define __CFG_H

#include "main.h"

void Cfg_Load(void);       /* 上电调用，从 Flash 恢复阈值 */
void Cfg_MarkDirty(void);  /* 阈值被修改时调用，启动 2s 延时 */
void Cfg_SaveIfDirty(void);/* 立即保存（离开设置页时用） */
void Cfg_Task(void);       /* 周期调用：脏标志持续 2s 后真正写入 */

#endif /* __CFG_H */
