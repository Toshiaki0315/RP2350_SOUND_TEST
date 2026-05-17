#include "audio_i2s.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/clocks.h"
#include "i2s_out.pio.h"
#include <math.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// ════════════════════════════════════════════════════════════
//  スタティック変数
// ════════════════════════════════════════════════════════════

// ダブルバッファ: 1フレーム(L+R)を 32bit ワードとして管理
static uint32_t audio_buffer[2][AUDIO_BUFFER_SAMPLES];
static int next_buffer_index = 0;

// DMA チャンネル
static int dma_chan;

// PIO インスタンスとステートマシン
static PIO audio_pio = pio0;
static uint audio_sm = 0;
static uint pio_offset;

// 再生状態
static float sine_phase = 0.0f;
static float volume = AUDIO_VOLUME_DEFAULT;
static float current_freq = (float)AUDIO_FREQ_HZ;
static bool playing = false;

// ════════════════════════════════════════════════════════════
//  内部ヘルパー関数
// ════════════════════════════════════════════════════════════

/**
 * @brief 指定されたバッファにサイン波を生成して詰め込む
 */
static void fill_audio_buffer(uint32_t* buffer, int samples) {
    float phase_inc = 2.0f * (float)M_PI * current_freq / (float)SAMPLE_RATE;
    
    for (int i = 0; i < samples; i++) {
        // -32767 〜 32767 の範囲でサイン波を生成
        float sample_f = sinf(sine_phase) * 32767.0f * volume;
        int16_t sample = (int16_t)sample_f;
        
        // 16bit L, 16bit R を 32bit ワードにパック
        // PIO 側で [31:16] が先に送出される（Left）、[15:0] が後に送出される（Right）
        buffer[i] = ((uint32_t)(uint16_t)sample << 16) | (uint32_t)(uint16_t)sample;
        
        sine_phase += phase_inc;
        if (sine_phase >= 2.0f * (float)M_PI) {
            sine_phase -= 2.0f * (float)M_PI;
        }
    }
}

/**
 * @brief DMA 完了割り込みハンドラ
 */
static void __isr dma_handler() {
    // 割り込みフラグのクリア
    dma_hw->ints0 = 1u << dma_chan;
    
    // 現在再生が終わったバッファとは逆側のバッファのアドレスをセットして再始動
    dma_channel_set_read_addr(dma_chan, audio_buffer[next_buffer_index], true);
    
    // 背景で次のバッファ（今再生が始まったバッファの次）を準備する
    int buffer_to_fill = 1 - next_buffer_index;
    fill_audio_buffer(audio_buffer[buffer_to_fill], AUDIO_BUFFER_SAMPLES);
    
    // 次回の割り込みで使うインデックスを更新
    next_buffer_index = buffer_to_fill;
}

// ════════════════════════════════════════════════════════════
//  公開 API 実装
// ════════════════════════════════════════════════════════════

void audio_i2s_init(void) {
    /* 
       [案A] 44.1kHz を厳密に出す場合は以下のようなオーバークロックが必要:
       set_sys_clock_khz(176400, true);
       
       [案B] 48kHz であれば 133MHz または 150MHz からきれいに分周可能。
       本実装では README の推奨に従いデフォルトクロックを前提とする。
    */

    // 0. PCM5101A の初期化 (Soft Mute 解除)
    gpio_init(PIN_PCM5101_XSMT);
    gpio_set_dir(PIN_PCM5101_XSMT, GPIO_OUT);
    gpio_put(PIN_PCM5101_XSMT, 1); // High でミュート解除
    printf("[Audio] PCM5101A XSMT (GP17) set to High (Unmuted).\n");

    // 1. PIO の設定
    pio_offset = pio_add_program(audio_pio, &i2s_out_program);
    audio_sm = pio_claim_unused_sm(audio_pio, true);
    i2s_out_program_init(audio_pio, audio_sm, pio_offset, PIN_I2S_BCK, PIN_I2S_DIN, SAMPLE_RATE);
    
    // 2. バッファの初期化（先行して2面分作成）
    sine_phase = 0.0f;
    fill_audio_buffer(audio_buffer[0], AUDIO_BUFFER_SAMPLES);
    fill_audio_buffer(audio_buffer[1], AUDIO_BUFFER_SAMPLES);
    next_buffer_index = 1; // 次に使うのは buffer[1]
    
    // 3. DMA の設定
    dma_chan = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(dma_chan);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32); // I2Sフレーム(L+R)単位
    channel_config_set_read_increment(&c, true);           // バッファを読み進める
    channel_config_set_write_increment(&c, false);          // PIO FIFO は固定
    channel_config_set_dreq(&c, pio_get_dreq(audio_pio, audio_sm, true)); // PIO TX DREQ
    
    dma_channel_configure(
        dma_chan,
        &c,
        &audio_pio->txf[audio_sm], // 転送先 (PIO TX FIFO)
        audio_buffer[0],           // 転送元 (Buffer 0)
        AUDIO_BUFFER_SAMPLES,      // 転送サンプル数
        false                      // まだスタートしない
    );
    
    // 4. DMA 割り込みの有効化
    dma_channel_set_irq0_enabled(dma_chan, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_handler);
    irq_set_enabled(DMA_IRQ_0, true);
}

void audio_i2s_start(void) {
    if (playing) return;
    playing = true;
    
    // PIO ステートマシンを有効化
    pio_sm_set_enabled(audio_pio, audio_sm, true);
    
    // DMA をトリガー（初期バッファ 0 から開始）
    dma_channel_set_read_addr(dma_chan, audio_buffer[0], true);
}

void audio_i2s_stop(void) {
    playing = false;
    pio_sm_set_enabled(audio_pio, audio_sm, false);
    dma_channel_abort(dma_chan);
}

void audio_i2s_set_volume(float vol) {
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 1.0f) vol = 1.0f;
    volume = vol;
}

float audio_i2s_get_volume(void) {
    return volume;
}

void audio_i2s_set_freq(float freq) {
    if (freq < 0.0f) freq = 0.0f;
    current_freq = freq;
}

float audio_i2s_get_freq(void) {
    return current_freq;
}

bool audio_i2s_is_playing(void) {
    return playing;
}
