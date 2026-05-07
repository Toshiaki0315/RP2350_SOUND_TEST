#include <stdio.h>
#include "pico/stdlib.h"
#include "audio_i2s.h"
#include "lcd_driver.h"
#include <math.h>

int main() {
    // 1. システム初期化 (USB シリアル)
    stdio_init_all();
    sleep_ms(2000); // シリアルモニタ接続待ち
    printf("\n========================================\n");
    printf(" RP2350 Sound Test Tool (I2S/DMA/PIO)\n");
    printf("========================================\n");

    // 2. LCD 初期化
    lcd_init();
    lcd_fill(COLOR_BLACK);
    
    lcd_draw_string(10, 10, "RP2350 Sound Test", COLOR_YELLOW, COLOR_BLACK, 2);
    lcd_draw_string(10, 40, "DAC: PCM5101A (I2S)", COLOR_WHITE, COLOR_BLACK, 1);
    lcd_draw_string(10, 60, "Freq: 440Hz Sine Wave", COLOR_WHITE, COLOR_BLACK, 1);
    
    char rate_str[32];
    sprintf(rate_str, "Rate: %d Hz", SAMPLE_RATE);
    lcd_draw_string(10, 80, rate_str, COLOR_WHITE, COLOR_BLACK, 1);

    // 3. オーディオエンジン初期化
    printf("[Main] Initializing Audio Engine...\n");
    audio_i2s_init();
    
    printf("[Main] Starting Playback...\n");
    audio_i2s_start();
    
    lcd_draw_string(10, 120, "Status: PLAYING", COLOR_GREEN, COLOR_BLACK, 2);

    // 4. メインループ (アニメーション表示)
    uint32_t frame = 0;
    while (true) {
        // 簡易波形アニメーション (下半分)
        int center_y = 240;
        int last_y = center_y;
        
        // 前の波形を消去
        lcd_fill_rect(0, 200, 240, 80, COLOR_BLACK);
        
        for (int x = 0; x < 240; x += 2) {
            float phase = (float)x * 0.1f + (float)frame * 0.2f;
            int y = center_y + (int)(sinf(phase) * 30.0f);
            
            lcd_fill_rect(x, y, 2, 2, COLOR_BLUE);
        }
        
        frame++;
        
        // 1秒おきにハートビートをシリアル出力
        if (frame % 50 == 0) {
            printf("[Main] Heartbeat - Playing...\n");
        }
        
        sleep_ms(20);
    }

    return 0;
}
