#pragma once
#include <stdint.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

// ════════════════════════════════════════════════════════════
//  ピン定義 (Waveshare RP2350-Touch-LCD-2.8)
// ════════════════════════════════════════════════════════════
#define PIN_LCD_SCLK    10
#define PIN_LCD_MOSI    11
#define PIN_LCD_MISO    12
#define PIN_LCD_CS      13
#define PIN_LCD_DC      14
#define PIN_LCD_RST     15
#define PIN_LCD_BL      16

#define LCD_SPI_PORT    spi1

// ════════════════════════════════════════════════════════════
//  ディスプレイ設定
// ════════════════════════════════════════════════════════════
#define LCD_WIDTH       240
#define LCD_HEIGHT      320

// RGB565 色定義
#define COLOR_BLACK     0x0000
#define COLOR_WHITE     0xFFFF
#define COLOR_RED       0xF800
#define COLOR_GREEN     0x07E0
#define COLOR_BLUE      0x001F
#define COLOR_GRAY      0x8410
#define COLOR_YELLOW    0xFFE0

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief LCD を初期化する。
 */
void lcd_init(void);

/**
 * @brief 指定した色で画面全体を塗りつぶす。
 * @param color RGB565 色データ
 */
void lcd_fill(uint16_t color);

/**
 * @brief 指定した範囲を塗りつぶす。
 */
void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/**
 * @brief 1文字描画する (8x8 font)。
 */
void lcd_draw_char(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg, uint8_t size);

/**
 * @brief 文字列を描画する。
 */
void lcd_draw_string(uint16_t x, uint16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size);

/**
 * @brief バックライトの明るさを設定する (0-255)。
 */
void lcd_set_backlight(uint8_t brightness);

#ifdef __cplusplus
}
#endif
