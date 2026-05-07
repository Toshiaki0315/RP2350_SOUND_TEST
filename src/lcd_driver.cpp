#include "lcd_driver.h"
#include "hal_font.h"
#include "hardware/pwm.h"
#include <string.h>
#include <stdio.h>

// ════════════════════════════════════════════════════════════
//  内部ヘルパー
// ════════════════════════════════════════════════════════════

static void lcd_write_cmd(uint8_t cmd) {
    gpio_put(PIN_LCD_CS, 0);
    gpio_put(PIN_LCD_DC, 0);
    spi_write_blocking(LCD_SPI_PORT, &cmd, 1);
    gpio_put(PIN_LCD_CS, 1);
}

static void lcd_write_data(uint8_t data) {
    gpio_put(PIN_LCD_CS, 0);
    gpio_put(PIN_LCD_DC, 1);
    spi_write_blocking(LCD_SPI_PORT, &data, 1);
    gpio_put(PIN_LCD_CS, 1);
}

static void lcd_set_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint16_t x1 = x + w - 1;
    uint16_t y1 = y + h - 1;

    lcd_write_cmd(0x2A); // CASET
    lcd_write_data(x >> 8);
    lcd_write_data(x & 0xFF);
    lcd_write_data(x1 >> 8);
    lcd_write_data(x1 & 0xFF);

    lcd_write_cmd(0x2B); // RASET
    lcd_write_data(y >> 8);
    lcd_write_data(y & 0xFF);
    lcd_write_data(y1 >> 8);
    lcd_write_data(y1 & 0xFF);

    lcd_write_cmd(0x2C); // RAMWR
}

// ════════════════════════════════════════════════════════════
//  公開 API
// ════════════════════════════════════════════════════════════

void lcd_init(void) {
    // SPI 初期化 (80MHz)
    spi_init(LCD_SPI_PORT, 80 * 1000 * 1000);
    gpio_set_function(PIN_LCD_SCLK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_LCD_MOSI, GPIO_FUNC_SPI);
    
    // GPIO 初期化
    gpio_init(PIN_LCD_CS);
    gpio_set_dir(PIN_LCD_CS, GPIO_OUT);
    gpio_put(PIN_LCD_CS, 1);

    gpio_init(PIN_LCD_DC);
    gpio_set_dir(PIN_LCD_DC, GPIO_OUT);

    gpio_init(PIN_LCD_RST);
    gpio_set_dir(PIN_LCD_RST, GPIO_OUT);

    // バックライト初期化 (PWM)
    gpio_set_function(PIN_LCD_BL, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(PIN_LCD_BL);
    pwm_set_wrap(slice_num, 255);
    pwm_set_chan_level(slice_num, pwm_gpio_to_channel(PIN_LCD_BL), 255); // Full brightness
    pwm_set_enabled(slice_num, true);

    // ハードウェアリセット
    gpio_put(PIN_LCD_RST, 1); sleep_ms(50);
    gpio_put(PIN_LCD_RST, 0); sleep_ms(50);
    gpio_put(PIN_LCD_RST, 1); sleep_ms(150);

    // ST7789 初期化コマンド
    lcd_write_cmd(0x36); lcd_write_data(0x00); // MADCTL: Top to Bottom, Left to Right
    lcd_write_cmd(0x3A); lcd_write_data(0x05); // COLMOD: 16bit color
    lcd_write_cmd(0x21); // INVON: IPS inversion
    
    lcd_write_cmd(0xB2); // Porch setting
    lcd_write_data(0x0C); lcd_write_data(0x0C); lcd_write_data(0x00); lcd_write_data(0x33); lcd_write_data(0x33);
    
    lcd_write_cmd(0xB7); lcd_write_data(0x35); // Gate Control
    lcd_write_cmd(0xBB); lcd_write_data(0x19); // VCOM setting
    lcd_write_cmd(0xC0); lcd_write_data(0x2C); // LCM Control
    lcd_write_cmd(0xC2); lcd_write_data(0x01); // VDV and VRH Command Enable
    lcd_write_cmd(0xC3); lcd_write_data(0x12); // VRH set
    lcd_write_cmd(0xC4); lcd_write_data(0x20); // VDV set
    lcd_write_cmd(0xC6); lcd_write_data(0x0F); // FR Control
    lcd_write_cmd(0xD0); lcd_write_data(0xA4); lcd_write_data(0xA1); // Power Control
    
    lcd_write_cmd(0x11); // Sleep Out
    sleep_ms(120);
    lcd_write_cmd(0x29); // Display On
    
    printf("[LCD] ST7789 Initialized.\n");
}

void lcd_fill(uint16_t color) {
    lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    if (x + w > LCD_WIDTH) w = LCD_WIDTH - x;
    if (y + h > LCD_HEIGHT) h = LCD_HEIGHT - y;

    lcd_set_window(x, y, w, h);

    uint8_t color_buf[2] = { (uint8_t)(color >> 8), (uint8_t)(color & 0xFF) };
    
    gpio_put(PIN_LCD_CS, 0);
    gpio_put(PIN_LCD_DC, 1);
    for (uint32_t i = 0; i < (uint32_t)w * h; i++) {
        spi_write_blocking(LCD_SPI_PORT, color_buf, 2);
    }
    gpio_put(PIN_LCD_CS, 1);
}

void lcd_draw_char(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg, uint8_t size) {
    if (c < 32 || c > 126) return;
    uint8_t char_idx = (uint8_t)c;

    for (int8_t i = 0; i < 8; i++) {
        uint8_t line = BASIC_FONT[char_idx][i];
        for (int8_t j = 0; j < 8; j++) {
            if (line & (0x80 >> j)) {
                lcd_fill_rect(x + j * size, y + i * size, size, size, color);
            } else if (bg != color) {
                lcd_fill_rect(x + j * size, y + i * size, size, size, bg);
            }
        }
    }
}

void lcd_draw_string(uint16_t x, uint16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size) {
    while (*str) {
        lcd_draw_char(x, y, *str++, color, bg, size);
        x += 8 * size;
        if (x + 8 * size > LCD_WIDTH) {
            x = 0;
            y += 8 * size;
        }
    }
}

void lcd_set_backlight(uint8_t brightness) {
    pwm_set_chan_level(pwm_gpio_to_slice_num(PIN_LCD_BL), pwm_gpio_to_channel(PIN_LCD_BL), brightness);
}
