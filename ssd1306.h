/*
 * SSD1306 OLED driver for STM32.
 * Copyright (c) 2015 Tilen Majerle <tilen@majerle.eu>.
 * Copyright (c) 2016 Alexander Lutsai <s.lyra@ya.ru>.
 * Modified in this collection on 2026-11-29.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * See COPYING for the license and warranty terms.
 */
#ifndef SSD1306_H
#define SSD1306_H 100

#include <stdint.h>

#ifndef SSD1306_HAL_HEADER
#define SSD1306_HAL_HEADER "stm32f1xx_hal.h"
#endif
#include SSD1306_HAL_HEADER
#include "fonts.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SSD1306_I2C_HANDLE
#define SSD1306_I2C_HANDLE hi2c1
#endif
#ifndef SSD1306_I2C_ADDR
#define SSD1306_I2C_ADDR (0x3cU << 1)
#endif
#ifndef SSD1306_WIDTH
#define SSD1306_WIDTH 128U
#endif
#ifndef SSD1306_HEIGHT
#define SSD1306_HEIGHT 64U
#endif
#ifndef ssd1306_I2C_TIMEOUT
#define ssd1306_I2C_TIMEOUT 20U
#endif

typedef enum {
    SSD1306_COLOR_BLACK = 0,
    SSD1306_COLOR_WHITE = 1
} SSD1306_COLOR_t;

HAL_StatusTypeDef SSD1306_InitChecked(void);
HAL_StatusTypeDef SSD1306_UpdateScreenChecked(void);
uint8_t SSD1306_Init(void);
void SSD1306_UpdateScreen(void);
void SSD1306_Clear(void);
void SSD1306_ON(void);
void SSD1306_OFF(void);

void SSD1306_ToggleInvert(void);
void SSD1306_Fill(SSD1306_COLOR_t color);
void SSD1306_DrawPixel(uint16_t x, uint16_t y, SSD1306_COLOR_t color);
void SSD1306_GotoXY(uint16_t x, uint16_t y);
char SSD1306_Putc(char ch, FontDef_t *font, SSD1306_COLOR_t color);
char SSD1306_Puts(char *str, FontDef_t *font, SSD1306_COLOR_t color);
void SSD1306_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, SSD1306_COLOR_t color);
void SSD1306_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t color);
void SSD1306_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t color);
void SSD1306_DrawTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                          uint16_t x3, uint16_t y3, SSD1306_COLOR_t color);
void SSD1306_DrawFilledTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                                uint16_t x3, uint16_t y3, SSD1306_COLOR_t color);
void SSD1306_DrawCircle(int16_t x, int16_t y, int16_t radius, SSD1306_COLOR_t color);
void SSD1306_DrawFilledCircle(int16_t x, int16_t y, int16_t radius, SSD1306_COLOR_t color);
void SSD1306_DrawBitmap(int16_t x, int16_t y, const unsigned char *bitmap,
                         int16_t w, int16_t h, uint16_t color);

void SSD1306_ScrollRight(uint8_t start_page, uint8_t end_page);
void SSD1306_ScrollLeft(uint8_t start_page, uint8_t end_page);
void SSD1306_Scrolldiagright(uint8_t start_page, uint8_t end_page);
void SSD1306_Scrolldiagleft(uint8_t start_page, uint8_t end_page);
void SSD1306_Stopscroll(void);
void SSD1306_InvertDisplay(int inverted);

void ssd1306_I2C_Init(void);
void ssd1306_I2C_Write(uint8_t address, uint8_t reg, uint8_t data);
void ssd1306_I2C_WriteMulti(uint8_t address, uint8_t reg, uint8_t *data, uint16_t count);

#ifdef __cplusplus
}
#endif
#endif
