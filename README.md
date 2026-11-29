# SSD1306 OLED Graphics for STM32

[![Driver license: GPL-3.0-or-later](https://img.shields.io/badge/driver-GPL--3.0--or--later-blue)](COPYING) [![License: MIT contributions](https://img.shields.io/badge/contributions-MIT-blue)](LICENSE) ![HAL I2C](https://img.shields.io/badge/STM32-HAL%20I2C-1769aa) [![Sponsor AndiArvy](https://img.shields.io/badge/GitHub%20Sponsors-AndiArvy-ea4aaa?logo=githubsponsors)](https://github.com/sponsors/AndiArvy)

Drive an SSD1306 I²C OLED with a monochrome framebuffer, fonts, geometric drawing, bitmaps, and controller scrolling. The driver batches commands and sends each page directly from the framebuffer.

## Installation and wiring

1. Add `ssd1306.c` and `fonts.c` to your build and this directory to the include path. Compile them as C11 or newer.
2. Enable STM32 HAL I²C and initialize a CubeMX I²C master. The default driver uses `hi2c1` and `stm32f1xx_hal.h`. Override `SSD1306_I2C_HANDLE` with a global HAL handle name and `SSD1306_HAL_HEADER` with a quoted header for other projects.
3. Connect SCL and SDA to their I²C pins. Use pull-ups and a common ground. Use the supply voltage specified by your module and start with 100 kHz bus timing.
4. Choose the address from your display breakout. The typical 7-bit address is `0x3C`. Set `SSD1306_I2C_ADDR=(0x3DU<<1)` for a module configured as `0x3D`.

| Build definition | Default | Purpose |
| --- | --- | --- |
| `SSD1306_WIDTH` | 128 | Visible width, 1–128 |
| `SSD1306_HEIGHT` | 64 | Set to 32 for 128×32 glass |
| `SSD1306_I2C_ADDR` | `0x3C << 1` | Shifted I²C address passed to HAL |
| `ssd1306_I2C_TIMEOUT` | 20 ms | Per-transfer timeout |

Apply definitions to both the application and driver. The controller and the module's COM pin wiring must match the selected height. This driver targets SSD1306 with an internal charge pump. [Solomon Systech SSD1306 datasheet](https://www.olimex.com/Products/Modules/LCD/MOD-OLED-128x64/resources/SSD1306.pdf)

## Draw a screen

```c
#include "ssd1306.h"

HAL_StatusTypeDef ShowWelcome(void)
{
    HAL_StatusTypeDef status = SSD1306_InitChecked();
    if (status != HAL_OK) {
        return status;
    }

    char message[] = "STM32";
    SSD1306_Fill(SSD1306_COLOR_BLACK);
    SSD1306_GotoXY(0, 0);
    if (SSD1306_Puts(message, &Font_7x10, SSD1306_COLOR_WHITE) != 0) {
        return HAL_ERROR;
    }
    SSD1306_DrawLine(0, 12, 34, 12, SSD1306_COLOR_WHITE);
    return SSD1306_UpdateScreenChecked();
}
```

Call after initializing HAL and I²C. The checked functions return the HAL status and let the application handle timeouts or disconnected hardware. `SSD1306_Init()` returns 1 on success. `SSD1306_UpdateScreen()` is a compatibility wrapper that discards the HAL status.

## Drawing and updates

| Operation | Usage |
| --- | --- |
| Text | Set the cursor with `SSD1306_GotoXY()` and use `SSD1306_Putc()` or `SSD1306_Puts()` with `Font_7x10`, `Font_11x18`, or `Font_16x26` |
| Shapes | Draw pixels, lines, rectangles, triangles, and circles. Rectangle width and height are inclusive endpoint offsets, so 0 by 0 draws one pixel |
| Bitmap | Rows are MSB-first and padded to a whole byte. Supply `ceil(width / 8) * height` readable bytes. A set source bit draws the selected color |
| Invert | `SSD1306_ToggleInvert()` flips the framebuffer and the meaning of future drawing colors. `SSD1306_InvertDisplay()` sends the controller's inverse-display command immediately |
| Clear | `SSD1306_Fill()` modifies RAM. `SSD1306_Clear()` fills with logical black and sends the frame |
| Scroll | Set the start and end page for horizontal or diagonal scrolling. Pages are eight pixels tall and numbered from zero. Call `SSD1306_Stopscroll()` before redrawing after a scroll |

The origin is the top left. Text supports printable ASCII. `SSD1306_Puts()` returns the first character it could not draw, or zero for a complete string. For custom fonts, provide 95 glyphs, one per printable ASCII character, with `FontHeight` rows of 16-bit MSB-aligned bitmaps per glyph.

Draw a complete frame before calling `SSD1306_UpdateScreenChecked()`. Each refresh uses one command transaction and one data transaction per page. Framebuffer RAM is `width * height / 8` bytes. This library manages one display and uses blocking I²C. Serialize access if you draw or update from more than one task.

If the panel stays blank, check the real I²C address, panel dimensions, and module controller. If I²C returns a transient error mid-refresh, retry the full update after bus recovery. Reinitialize after cycling display power.

## Sponsorship and license

Support maintenance through [GitHub Sponsors](https://github.com/sponsors/AndiArvy). The driver and fonts derive from work by Tilen Majerle and Alexander Lutsai and are distributed under [GPL-3.0-or-later](COPYING). The [MIT license](LICENSE) separately covers the collection maintainer's original contributions.
