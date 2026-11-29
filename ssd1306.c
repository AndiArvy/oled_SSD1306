/*
 * SSD1306 OLED driver for STM32.
 * Copyright (c) 2015 Tilen Majerle <tilen@majerle.eu>.
 * Copyright (c) 2016 Alexander Lutsai <s.lyra@ya.ru>.
 * Modified in this collection on 2026-11-29.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * See COPYING for the license and warranty terms.
 */
#include "ssd1306.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(SSD1306_WIDTH >= 1U && SSD1306_WIDTH <= 128U, "Invalid SSD1306 width");
_Static_assert(SSD1306_HEIGHT == 32U || SSD1306_HEIGHT == 64U, "Use a 32- or 64-pixel SSD1306 panel");

enum {
    PAGES = SSD1306_HEIGHT / 8U,
    COMMAND = 0x00,
    PIXEL_DATA = 0x40,
    SCROLL_OFF = 0x2e,
    SCROLL_ON = 0x2f
};

extern I2C_HandleTypeDef SSD1306_I2C_HANDLE;
static uint8_t framebuffer[SSD1306_WIDTH * PAGES];
static uint16_t cursor_x, cursor_y;
static bool initialized, inverted;

static HAL_StatusTypeDef write_bytes(uint8_t address, uint8_t control, uint8_t *data, uint16_t length)
{
    if (data == NULL || length == 0U) {
        return HAL_ERROR;
    }
    /* The HAL memory-address phase sends the SSD1306 control byte. */
    return HAL_I2C_Mem_Write(&SSD1306_I2C_HANDLE, address, control,
                            I2C_MEMADD_SIZE_8BIT, data, length, ssd1306_I2C_TIMEOUT);
}

static HAL_StatusTypeDef write_commands(uint8_t *commands, uint16_t length)
{
    return write_bytes(SSD1306_I2C_ADDR, COMMAND, commands, length);
}

static HAL_StatusTypeDef update_pages(void)
{
    for (unsigned page = 0; page < PAGES; ++page) {
        uint8_t commands[] = {(uint8_t)(0xb0U + page), 0x00, 0x10};
        HAL_StatusTypeDef status = write_commands(commands, sizeof(commands));
        if (status != HAL_OK) {
            return status;
        }
        status = write_bytes(SSD1306_I2C_ADDR, PIXEL_DATA,
                             framebuffer + page * SSD1306_WIDTH, SSD1306_WIDTH);
        if (status != HAL_OK) {
            return status;
        }
    }
    return HAL_OK;
}

HAL_StatusTypeDef SSD1306_InitChecked(void)
{
    initialized = false;
    ssd1306_I2C_Init();
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(
        &SSD1306_I2C_HANDLE, SSD1306_I2C_ADDR, 1, ssd1306_I2C_TIMEOUT);
    if (status != HAL_OK) {
        return status;
    }

    uint8_t setup[] = {
        0xae, SCROLL_OFF, 0x20, 0x02, /* Display off, page addressing. */
        0xc8, 0x40, 0x81, 0xff, 0xa1, 0xa6,
        0xa8, SSD1306_HEIGHT - 1U,
        0xa4, 0xd3, 0x00, 0xd5, 0xf0, 0xd9, 0x22,
        0xda, SSD1306_HEIGHT == 64U ? 0x12 : 0x02,
        0xdb, 0x20, 0x8d, 0x14
    };
    status = write_commands(setup, sizeof(setup));
    if (status != HAL_OK) {
        return status;
    }

    cursor_x = 0;
    cursor_y = 0;
    inverted = false;
    memset(framebuffer, 0, sizeof(framebuffer));
    status = update_pages();
    if (status == HAL_OK) {
        uint8_t command = 0xaf;
        status = write_commands(&command, 1);
    }
    initialized = status == HAL_OK;
    return status;
}

HAL_StatusTypeDef SSD1306_UpdateScreenChecked(void)
{
    return initialized ? update_pages() : HAL_ERROR;
}

uint8_t SSD1306_Init(void)
{
    return SSD1306_InitChecked() == HAL_OK;
}

void SSD1306_UpdateScreen(void)
{
    (void)SSD1306_UpdateScreenChecked();
}

void SSD1306_ON(void)
{
    uint8_t commands[] = {0x8d, 0x14, 0xaf};
    (void)write_commands(commands, sizeof(commands));
}

void SSD1306_OFF(void)
{
    uint8_t commands[] = {0xae, 0x8d, 0x10};
    (void)write_commands(commands, sizeof(commands));
}

void SSD1306_ToggleInvert(void)
{
    inverted = !inverted;
    for (size_t i = 0; i < sizeof(framebuffer); ++i) {
        framebuffer[i] = (uint8_t)~framebuffer[i];
    }
}

void SSD1306_InvertDisplay(int enabled)
{
    uint8_t command = enabled ? 0xa7U : 0xa6U;
    (void)write_commands(&command, 1);
}

void SSD1306_Fill(SSD1306_COLOR_t color)
{
    memset(framebuffer, (color == SSD1306_COLOR_WHITE) != inverted ? 0xff : 0,
           sizeof(framebuffer));
}

void SSD1306_Clear(void)
{
    SSD1306_Fill(SSD1306_COLOR_BLACK);
    SSD1306_UpdateScreen();
}

static void draw_span(int32_t x0, int32_t x1, int32_t y, SSD1306_COLOR_t color)
{
    if (y < 0 || y >= (int32_t)SSD1306_HEIGHT) {
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (x1 >= (int32_t)SSD1306_WIDTH) {
        x1 = (int32_t)SSD1306_WIDTH - 1;
    }
    if (x0 > x1) {
        return;
    }

    uint8_t *pixel = framebuffer + (size_t)(y / 8) * SSD1306_WIDTH + (size_t)x0;
    uint8_t mask = (uint8_t)(1U << (y % 8));
    if ((color == SSD1306_COLOR_WHITE) != inverted) {
        for (int32_t x = x0; x <= x1; ++x) {
            *pixel++ |= mask;
        }
    } else {
        for (int32_t x = x0; x <= x1; ++x) {
            *pixel++ &= (uint8_t)~mask;
        }
    }
}

void SSD1306_DrawPixel(uint16_t x, uint16_t y, SSD1306_COLOR_t color)
{
    draw_span(x, x, y, color);
}

void SSD1306_GotoXY(uint16_t x, uint16_t y)
{
    cursor_x = x;
    cursor_y = y;
}

char SSD1306_Putc(char ch, FontDef_t *font, SSD1306_COLOR_t color)
{
    if (font == NULL || font->data == NULL || ch < ' ' || ch > '~' ||
        font->FontWidth == 0U || font->FontWidth > 16U || font->FontHeight == 0U ||
        (uint32_t)cursor_x + font->FontWidth > SSD1306_WIDTH ||
        (uint32_t)cursor_y + font->FontHeight > SSD1306_HEIGHT) {
        return 0;
    }

    const uint16_t *glyph = font->data + (size_t)(ch - ' ') * font->FontHeight;
    SSD1306_COLOR_t background = color == SSD1306_COLOR_WHITE
                               ? SSD1306_COLOR_BLACK : SSD1306_COLOR_WHITE;
    for (uint16_t row = 0; row < font->FontHeight; ++row) {
        for (uint16_t column = 0; column < font->FontWidth; ++column) {
            bool set = (glyph[row] & (0x8000U >> column)) != 0U;
            SSD1306_DrawPixel((uint16_t)(cursor_x + column), (uint16_t)(cursor_y + row),
                               set ? color : background);
        }
    }
    cursor_x = (uint16_t)(cursor_x + font->FontWidth);
    return ch;
}

char SSD1306_Puts(char *str, FontDef_t *font, SSD1306_COLOR_t color)
{
    while (str != NULL && *str != '\0') {
        if (SSD1306_Putc(*str, font, color) != *str) {
            return *str;
        }
        ++str;
    }
    return 0;
}

static int32_t clip_x(int32_t x)
{
    return x < (int32_t)SSD1306_WIDTH ? x : (int32_t)SSD1306_WIDTH - 1;
}

static int32_t clip_y(int32_t y)
{
    return y < (int32_t)SSD1306_HEIGHT ? y : (int32_t)SSD1306_HEIGHT - 1;
}

static void draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, SSD1306_COLOR_t color)
{
    if (y0 == y1) {
        draw_span(x0 < x1 ? x0 : x1, x0 < x1 ? x1 : x0, y0, color);
        return;
    }

    int32_t dx = abs(x1 - x0), dy = abs(y1 - y0);
    int32_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int32_t error = (dx > dy ? dx : -dy) / 2;
    for (;;) {
        draw_span(x0, x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int32_t previous = error;
        if (previous > -dx) {
            error -= dy;
            x0 += sx;
        }
        if (previous < dy) {
            error += dx;
            y0 += sy;
        }
    }
}

void SSD1306_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, SSD1306_COLOR_t color)
{
    draw_line(clip_x(x0), clip_y(y0), clip_x(x1), clip_y(y1), color);
}

void SSD1306_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t color)
{
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) {
        return;
    }
    int32_t right = clip_x((int32_t)x + w);
    int32_t bottom = clip_y((int32_t)y + h);
    draw_span(x, right, y, color);
    draw_span(x, right, bottom, color);
    draw_line(x, y, x, bottom, color);
    draw_line(right, y, right, bottom, color);
}

void SSD1306_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t color)
{
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) {
        return;
    }
    int32_t right = clip_x((int32_t)x + w);
    int32_t bottom = clip_y((int32_t)y + h);
    for (int32_t row = y; row <= bottom; ++row) {
        draw_span(x, right, row, color);
    }
}

void SSD1306_DrawTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                          uint16_t x3, uint16_t y3, SSD1306_COLOR_t color)
{
    SSD1306_DrawLine(x1, y1, x2, y2, color);
    SSD1306_DrawLine(x2, y2, x3, y3, color);
    SSD1306_DrawLine(x3, y3, x1, y1, color);
}

void SSD1306_DrawFilledTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                                uint16_t x3, uint16_t y3, SSD1306_COLOR_t color)
{
    int32_t x = clip_x(x1), y = clip_y(y1);
    int32_t end_x = clip_x(x2), end_y = clip_y(y2);
    int32_t tip_x = clip_x(x3), tip_y = clip_y(y3);
    int32_t dx = abs(end_x - x), dy = abs(end_y - y);
    int32_t sx = x < end_x ? 1 : -1, sy = y < end_y ? 1 : -1;
    int32_t error = (dx > dy ? dx : -dy) / 2;

    for (;;) {
        draw_line(x, y, tip_x, tip_y, color);
        if (x == end_x && y == end_y) {
            break;
        }
        int32_t previous = error;
        if (previous > -dx) {
            error -= dy;
            x += sx;
        }
        if (previous < dy) {
            error += dx;
            y += sy;
        }
    }
}

static void draw_circle(int32_t cx, int32_t cy, int32_t radius,
                        SSD1306_COLOR_t color, bool filled)
{
    if (radius < 0 || cx + radius < 0 || cx - radius >= (int32_t)SSD1306_WIDTH ||
        cy + radius < 0 || cy - radius >= (int32_t)SSD1306_HEIGHT) {
        return;
    }

    int32_t x = 0, y = radius;
    int32_t error = 1 - radius;
    while (x <= y) {
        if (filled) {
            draw_span(cx - x, cx + x, cy + y, color);
            draw_span(cx - x, cx + x, cy - y, color);
            draw_span(cx - y, cx + y, cy + x, color);
            draw_span(cx - y, cx + y, cy - x, color);
        } else {
            draw_span(cx + x, cx + x, cy + y, color);
            draw_span(cx - x, cx - x, cy + y, color);
            draw_span(cx + x, cx + x, cy - y, color);
            draw_span(cx - x, cx - x, cy - y, color);
            draw_span(cx + y, cx + y, cy + x, color);
            draw_span(cx - y, cx - y, cy + x, color);
            draw_span(cx + y, cx + y, cy - x, color);
            draw_span(cx - y, cx - y, cy - x, color);
        }
        ++x;
        if (error < 0) {
            error += 2 * x + 1;
        } else {
            --y;
            error += 2 * (x - y) + 1;
        }
    }
}

void SSD1306_DrawCircle(int16_t x, int16_t y, int16_t radius, SSD1306_COLOR_t color)
{
    draw_circle(x, y, radius, color, false);
}

void SSD1306_DrawFilledCircle(int16_t x, int16_t y, int16_t radius, SSD1306_COLOR_t color)
{
    draw_circle(x, y, radius, color, true);
}

void SSD1306_DrawBitmap(int16_t x, int16_t y, const unsigned char *bitmap,
                         int16_t w, int16_t h, uint16_t color)
{
    if (bitmap == NULL || w <= 0 || h <= 0) {
        return;
    }
    size_t stride = ((size_t)w + 7U) / 8U;
    int32_t first_x = x < 0 ? -(int32_t)x : 0;
    int32_t first_y = y < 0 ? -(int32_t)y : 0;
    int32_t last_x = clip_x((int32_t)x + w - 1) - x;
    int32_t last_y = clip_y((int32_t)y + h - 1) - y;
    if (first_x > last_x || first_y > last_y) {
        return;
    }

    SSD1306_COLOR_t ink = color == 0U ? SSD1306_COLOR_BLACK : SSD1306_COLOR_WHITE;
    for (int32_t row = first_y; row <= last_y; ++row) {
        const unsigned char *source = bitmap + (size_t)row * stride;
        for (int32_t column = first_x; column <= last_x; ++column) {
            if ((source[column / 8] & (0x80U >> (column % 8))) != 0U) {
                draw_span(x + column, x + column, y + row, ink);
            }
        }
    }
}

static void start_scroll(uint8_t command, uint8_t first, uint8_t last, bool diagonal)
{
    if (first > last || last >= PAGES) {
        return;
    }
    if (diagonal) {
        uint8_t commands[] = {
            SCROLL_OFF, 0xa3, 0x00, SSD1306_HEIGHT,
            command, 0x00, first, 0x00, last, 0x01, SCROLL_ON
        };
        (void)write_commands(commands, sizeof(commands));
    } else {
        uint8_t commands[] = {
            SCROLL_OFF, command, 0x00, first, 0x00, last, 0x00, 0xff, SCROLL_ON
        };
        (void)write_commands(commands, sizeof(commands));
    }
}

void SSD1306_ScrollRight(uint8_t start_page, uint8_t end_page)
{
    start_scroll(0x26, start_page, end_page, false);
}

void SSD1306_ScrollLeft(uint8_t start_page, uint8_t end_page)
{
    start_scroll(0x27, start_page, end_page, false);
}

void SSD1306_Scrolldiagright(uint8_t start_page, uint8_t end_page)
{
    start_scroll(0x29, start_page, end_page, true);
}

void SSD1306_Scrolldiagleft(uint8_t start_page, uint8_t end_page)
{
    start_scroll(0x2a, start_page, end_page, true);
}

void SSD1306_Stopscroll(void)
{
    uint8_t command = SCROLL_OFF;
    (void)write_commands(&command, 1);
}

void ssd1306_I2C_Init(void)
{
    HAL_Delay(20); /* CubeMX or the application owns I2C peripheral setup. */
}

void ssd1306_I2C_Write(uint8_t address, uint8_t reg, uint8_t data)
{
    (void)write_bytes(address, reg, &data, 1);
}

void ssd1306_I2C_WriteMulti(uint8_t address, uint8_t reg, uint8_t *data, uint16_t count)
{
    (void)write_bytes(address, reg, data, count);
}
