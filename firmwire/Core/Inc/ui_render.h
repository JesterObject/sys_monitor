#ifndef SYS_MONITOR_UI_RENDER_H
#define SYS_MONITOR_UI_RENDER_H

#include <stdio.h>

#include "st7735.h"
#include "fonts.h"

// Структура состояния для исключения лишних перерисовок
typedef struct {
    uint8_t  prev_pct;
    uint16_t prev_used_10;
    uint16_t prev_total_10;
} MemBlockState_t;

// Отрисовать иконку.
void SysMonitor_UI_DrawIcon16x16(uint16_t x, uint16_t y, const uint16_t* icon);

// Отрисовать прогресс-бар
void SysMonitor_UI_DrawProgressBarNoFlicker(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t percent,
	uint16_t fg_color, uint16_t bg_color);

// Общая функция обновления карточки памяти
void SysMonitor_UI_UpdateMemBlock(MemBlockState_t* state, uint16_t top_y, uint16_t bar_y,
                           uint8_t pct, float used_gb, float total_gb, uint16_t accent_color);
// Инициализщация UI
void SysMonitor_UI_Init(void);

// ОБновление UID
void SysMonitor_UI_Update(uint8_t cpu_pct,
               uint8_t ram_pct,  float ram_used_gb,  float ram_total_gb,
               uint8_t swap_pct, float swap_used_gb, float swap_total_gb);


void SysMonitor_WriteCentered(uint16_t y, const char* str, FontDef font, uint16_t color, uint16_t bg);

// --- Экран ожидания подключения к ПК ---
void SysMonitor_UI_ShowWaitingScreen(void);

// Лёгкая анимация «бегущего» бегунка без мерцания (вызывать в цикле ожидания)
void SysMonitor_UI_UpdateWaiting(void);
#endif //SYS_MONITOR_UI_RENDER_H
