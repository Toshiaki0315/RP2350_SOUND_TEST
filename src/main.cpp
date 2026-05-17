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

    // 4. メインループ (アニメーションと音階・音量テスト)
    uint32_t frame = 0;
    
    // 音階の周波数 (C4, D4, E4, F4, G4, A4, B4, C5)
    const float scale_freqs[] = {261.63f, 293.66f, 329.63f, 349.23f, 392.00f, 440.00f, 493.88f, 523.25f};
    const char* scale_names[] = {"C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"};
    const float test_volumes[] = {0.1f, 0.5f, 1.0f};
    
    int current_note = 0;
    int current_vol_idx = 1;
    
    audio_i2s_set_freq(scale_freqs[current_note]);
    audio_i2s_set_volume(test_volumes[current_vol_idx]);

    while (true) {
        // 1秒ごと(50フレームごと)に音階を変更
        if (frame % 50 == 0) {
            audio_i2s_set_freq(scale_freqs[current_note]);
            
            char info_str[64];
            sprintf(info_str, "Note: %-2s (%.1fHz) Vol: %.1f ", 
                    scale_names[current_note], 
                    scale_freqs[current_note], 
                    test_volumes[current_vol_idx]);
            
            // 画面の古いテキストを上書き消去してから描画
            lcd_fill_rect(10, 60, 240, 16, COLOR_BLACK);
            lcd_draw_string(10, 60, info_str, COLOR_WHITE, COLOR_BLACK, 1);
            printf("[Main] %s\n", info_str);
            
            current_note++;
            if (current_note >= 8) {
                current_note = 0;
                current_vol_idx = (current_vol_idx + 1) % 3; // 音量を切り替え
                audio_i2s_set_volume(test_volumes[current_vol_idx]);
            }
        }

        // 簡易波形アニメーション (下半分)
        int center_y = 240;
        
        // 前の波形を消去
        lcd_fill_rect(0, 200, 240, 80, COLOR_BLACK);
        
        // 周波数に合わせて波形の細かさを変える
        float wave_scale = audio_i2s_get_freq() / 440.0f;
        // 音量に合わせて波形の振幅を変える
        float amp = audio_i2s_get_volume() * 50.0f;
        
        for (int x = 0; x < 240; x += 2) {
            float phase = (float)x * 0.1f * wave_scale + (float)frame * 0.2f;
            int y = center_y + (int)(sinf(phase) * amp);
            
            lcd_fill_rect(x, y, 2, 2, COLOR_BLUE);
        }
        
        frame++;
        sleep_ms(20);
    }

    return 0;
}
