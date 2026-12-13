#include "stm32f1xx_hal.h"
#include "ui_render.h"

#include <string.h>

// Палитра RGB565
#define UI_BG_MAIN      0x10A2  // Тёмный графит
#define UI_BG_CARD      0x2124  // Фон карточек
#define UI_TEXT_MUTED   0x9CD3  // Приглушённый серый
#define UI_TEXT_MAIN    0xF7BE  // Мягкий белый
#define UI_COLOR_CPU    0x07FF  // Бирюзовый для CPU
#define UI_COLOR_RAM    0x07E0  // Зелёный для RAM
#define UI_COLOR_SWAP   0xFD20  // Оранжевый для SWAP

// Геометрия прогресс-баров
#define BAR_X           12
#define BAR_W           138
#define BAR_H           6
#define CPU_BAR_Y       27
#define RAM_BAR_Y       72
#define SWAP_BAR_Y      116

extern const uint16_t icon_cpu_16x16[256];
extern const uint16_t icon_ram_16x16[256];
extern const uint16_t icon_swap_16x16[256];

uint8_t         prev_cpu = 255;
MemBlockState_t ram_state  = {255, 65535, 65535};
MemBlockState_t swap_state = {255, 65535, 65535};

void DrawIcon16x16(uint16_t x, uint16_t y, const uint16_t* icon)
{
	for (uint8_t row = 0; row < 16; row++)
	{
		for (uint8_t col = 0; col < 16; col++)
		{
			ST7735_DrawPixel(x + col, y + row, icon[row * 16 + col]);
		}
	}
}

void DrawProgressBarNoFlicker(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t percent,
    uint16_t fg_color, uint16_t bg_color)
{
    if (percent > 100) percent = 100;
    uint16_t fill_w = (w * percent) / 100;

    if (fill_w > 0) {
        ST7735_FillRectangle(x, y, fill_w, h, fg_color);
    }
    if (fill_w < w) {
        ST7735_FillRectangle(x + fill_w, y, w - fill_w, h, bg_color);
    }
}

void UpdateMemBlock(MemBlockState_t* state, uint16_t top_y, uint16_t bar_y,
                           uint8_t pct, float used_gb, float total_gb, uint16_t accent_color)
{
    char buf[16];
    if (pct > 100) pct = 100;

    // 1. Проценты и шкала
    if (pct != state->prev_pct) {
        state->prev_pct = pct;
        snprintf(buf, sizeof(buf), "%3d%%", pct);
        ST7735_WriteString(106, top_y + 4, buf, Font_11x18, UI_TEXT_MAIN, UI_BG_CARD);
        DrawProgressBarNoFlicker(BAR_X, bar_y, BAR_W, BAR_H, pct, accent_color, UI_BG_MAIN);
    }

    // 2. Абсолютное значение в ГБ (без float в printf)
    uint16_t used_10  = (uint16_t)(used_gb * 10.0f + 0.5f);
    uint16_t total_10 = (uint16_t)(total_gb * 10.0f + 0.5f);

    if (used_10 != state->prev_used_10 || total_10 != state->prev_total_10) {
        state->prev_used_10  = used_10;
        state->prev_total_10 = total_10;

        char raw[16];
        snprintf(raw, sizeof(raw), "%u.%u/%u.%uG",
                 used_10 / 10, used_10 % 10,
                 total_10 / 10, total_10 % 10);
        snprintf(buf, sizeof(buf), "%-10s", raw);

        ST7735_WriteString(34, top_y + 16, buf, Font_7x10, accent_color, UI_BG_CARD);
    }
}

void UI_Init(void)
{
    ST7735_FillScreen(UI_BG_MAIN);

    // --- Карточка CPU (y: 4..36, высота 32) ---
    ST7735_FillRectangle(4, 4, 152, 32, UI_BG_CARD);
    ST7735_FillRectangle(4, 4, 3, 32, UI_COLOR_CPU);
    DrawIcon16x16(12, 8, icon_cpu_16x16);
    ST7735_WriteString(34, 11, "CPU", Font_7x10, UI_TEXT_MUTED, UI_BG_CARD);

    // --- Карточка RAM (y: 40..82, высота 42) ---
    ST7735_FillRectangle(4, 40, 152, 42, UI_BG_CARD);
    ST7735_FillRectangle(4, 40, 3, 42, UI_COLOR_RAM);
    DrawIcon16x16(12, 45, icon_ram_16x16);
    ST7735_WriteString(34, 44, "RAM", Font_7x10, UI_TEXT_MUTED, UI_BG_CARD);

    // --- Карточка SWAP (y: 86..126, высота 40) ---
    ST7735_FillRectangle(4, 86, 152, 40, UI_BG_CARD);
    ST7735_FillRectangle(4, 86, 3, 40, UI_COLOR_SWAP);
    DrawIcon16x16(12, 90, icon_swap_16x16);
    ST7735_WriteString(34, 89, "SWAP", Font_7x10, UI_TEXT_MUTED, UI_BG_CARD);

    // Сброс кэша для первой отрисовки
    prev_cpu = 255;
    ram_state  = (MemBlockState_t){255, 65535, 65535};
    swap_state = (MemBlockState_t){255, 65535, 65535};
}

void UI_Update(uint8_t cpu_pct,
               uint8_t ram_pct,  float ram_used_gb,  float ram_total_gb,
               uint8_t swap_pct, float swap_used_gb, float swap_total_gb) {
    char buf[8];

    // Обновление CPU
    if (cpu_pct > 100) cpu_pct = 100;
    if (cpu_pct != prev_cpu) {
        prev_cpu = cpu_pct;
        snprintf(buf, sizeof(buf), "%3d%%", cpu_pct);
        ST7735_WriteString(106, 7, buf, Font_11x18, UI_TEXT_MAIN, UI_BG_CARD);
        DrawProgressBarNoFlicker(BAR_X, CPU_BAR_Y, BAR_W, BAR_H, cpu_pct, UI_COLOR_CPU, UI_BG_MAIN);
    }

    // Обновление RAM и SWAP
    UpdateMemBlock(&ram_state,  40, RAM_BAR_Y,  ram_pct,  ram_used_gb,  ram_total_gb,  UI_COLOR_RAM);
    UpdateMemBlock(&swap_state, 86, SWAP_BAR_Y, swap_pct, swap_used_gb, swap_total_gb, UI_COLOR_SWAP);
}


void WriteCentered(uint16_t y, const char* str, FontDef font, uint16_t color, uint16_t bg) {
    uint16_t w = strlen(str) * font.width;
    uint16_t x = (160 > w) ? (160 - w) / 2 : 0;
    ST7735_WriteString(x, y, str, font, color, bg);
}

// --- Экран ожидания подключения к ПК ---
void UI_ShowWaitingScreen(void)
{
    ST7735_FillScreen(UI_BG_MAIN);

    // Центральная карточка (140x84 по центру экрана 160x128)
    ST7735_FillRectangle(10, 22, 140, 84, UI_BG_CARD);
    ST7735_FillRectangle(10, 22, 140, 3, UI_COLOR_CPU); // Верхняя акцентная полоска

    // Иконка по центру (x = 80 - 8 = 72)
    DrawIcon16x16(72, 33, icon_cpu_16x16);

    // Заголовок и статус
    WriteCentered(56, "SYS MONITOR", Font_11x18, UI_TEXT_MAIN, UI_BG_CARD);
    WriteCentered(78, "Waiting USB...", Font_7x10, UI_TEXT_MUTED, UI_BG_CARD);

    // Фон полоски анимации
    ST7735_FillRectangle(30, 94, 100, 4, UI_BG_MAIN);
}

// Лёгкая анимация «бегущего» бегунка без мерцания (вызывать в цикле ожидания)
void UI_UpdateWaiting(void) {
    static uint8_t pos = 0;
    static int8_t dir = 1;
    const uint16_t bar_x = 30;
    const uint16_t bar_w = 100;
    const uint16_t slider_w = 24;

    // Закрашиваем хвост перед сдвигом
    if (dir > 0 && pos > 0) {
        ST7735_FillRectangle(bar_x + pos - 1, 94, 2, 4, UI_BG_MAIN);
    } else if (dir < 0 && pos + slider_w < bar_w) {
        ST7735_FillRectangle(bar_x + pos + slider_w - 1, 94, 2, 4, UI_BG_MAIN);
    }

    // Рисуем сам бегунок
    ST7735_FillRectangle(bar_x + pos, 94, slider_w, 4, UI_COLOR_CPU);

    pos += dir * 2;
    if (pos + slider_w >= bar_w) {
        pos = bar_w - slider_w;
        dir = -1;
    } else if (pos <= 1) {
        pos = 0;
        dir = 1;
    }
}