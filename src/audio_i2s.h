#pragma once
#include <stdint.h>
#include <stdbool.h>

// ════════════════════════════════════════════════════════════
//  ピン定義（回路図ネットリスト準拠）
// ════════════════════════════════════════════════════════════
#define PIN_I2S_BCK     2   ///< GP2 : I2S ビットクロック → PCM5101A BCK (pin13)
#define PIN_I2S_LRCK    3   ///< GP3 : I2S ワードセレクト → PCM5101A LRCK (pin15)  ※ BCK+1
#define PIN_I2S_DIN     4   ///< GP4 : I2S データ出力    → PCM5101A DIN  (pin14)

// ════════════════════════════════════════════════════════════
//  PCM5101A 制御ピン
// ════════════════════════════════════════════════════════════
// XSMT (Soft Mute) は GP17 に接続されており、High で音が出力される。
// FLT/DEMP/FMT は回路図上でプルダウンされている。
#define PIN_PCM5101_XSMT    17  ///< GP17 : PCM5101A XSMT (pin17) -> High で解除

// ════════════════════════════════════════════════════════════
//  オーディオ設定
// ════════════════════════════════════════════════════════════

/// 案B（推奨）: 48kHz / システムクロックそのまま（RP2350 デフォルト）
/// 案A（コメント）: 44.1kHz / 176.4MHz オーバークロック → audio_i2s.cpp 参照
#define SAMPLE_RATE         48000   ///< サンプルレート [Hz]
#define AUDIO_FREQ_HZ       440     ///< 出力トーン周波数 [Hz]（A4 ラ音）
#define AUDIO_BITS          16      ///< ビット深度
#define AUDIO_CHANNELS      2       ///< チャンネル数（L/R）

/// DMA ダブルバッファ 1バッファあたりのサンプル数
/// 256 サンプル @ 48kHz = 約 5.3ms / バッファ
#define AUDIO_BUFFER_SAMPLES    256

/// デフォルト音量（0.0〜1.0）
#define AUDIO_VOLUME_DEFAULT    0.7f

// ════════════════════════════════════════════════════════════
//  公開 API
// ════════════════════════════════════════════════════════════

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief I2S / DMA / PIO を初期化する。
 *        この関数を呼んだ後に audio_i2s_start() で出力開始する。
 */
void audio_i2s_init(void);

/**
 * @brief サイン波の出力を開始する。
 *        audio_i2s_init() の後に呼ぶこと。
 */
void audio_i2s_start(void);

/**
 * @brief サイン波の出力を停止する（PIO / DMA を一時停止）。
 */
void audio_i2s_stop(void);

/**
 * @brief 音量を設定する。
 * @param vol 音量（0.0 = 無音, 1.0 = フルスケール）
 */
void audio_i2s_set_volume(float vol);

/**
 * @brief 現在の音量を返す。
 * @return 音量（0.0〜1.0）
 */
float audio_i2s_get_volume(void);

/**
 * @brief 再生周波数を設定する。
 * @param freq 周波数 [Hz]
 */
void audio_i2s_set_freq(float freq);

/**
 * @brief 現在の再生周波数を取得する。
 * @return 周波数 [Hz]
 */
float audio_i2s_get_freq(void);

/**
 * @brief 現在再生中かどうかを返す。
 * @return true = 再生中
 */
bool audio_i2s_is_playing(void);

#ifdef __cplusplus
}
#endif
