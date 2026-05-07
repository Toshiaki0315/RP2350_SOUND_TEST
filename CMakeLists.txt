cmake_minimum_required(VERSION 3.13)

# RP2350 / pico2 ボードを固定する（VSCode拡張が読み込まれる前に設定）
set(PICO_BOARD pico2 CACHE STRING "Board type" FORCE)
set(PICO_PLATFORM rp2350 CACHE STRING "Platform type" FORCE)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# Raspberry Pi Pico SDK のインポート
include(pico_sdk_import.cmake)

project(RP2350_SOUND_Test C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)

# SDK の初期化
pico_sdk_init()

# 実行ファイルの追加
add_executable(RP2350_SOUND_Test
    src/main.cpp
    src/audio_i2s.cpp
    src/lcd_driver.cpp
)

# PIO ファイルの生成（i2s_out.pio → i2s_out.pio.h）
pico_generate_pio_header(RP2350_SOUND_Test
    ${CMAKE_CURRENT_LIST_DIR}/pio/i2s_out.pio
)

# インクルードディレクトリ
target_include_directories(RP2350_SOUND_Test PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}  # PIO生成ヘッダ（pio/i2s_out.pio.h）
)

# リンクするライブラリ
#   - pico_stdlib      : 基本ライブラリ（GPIO/タイマ/USB CDC等）
#   - hardware_pio     : PIO制御（I2S波形生成）
#   - hardware_dma     : DMA転送（ダブルバッファリング）
#   - hardware_irq     : 割り込みハンドラ
#   - hardware_spi     : SPI制御（ST7789 LCD）
#   - hardware_clocks  : システムクロック設定（オーバークロック対応）
target_link_libraries(RP2350_SOUND_Test
    pico_stdlib
    hardware_pio
    hardware_dma
    hardware_irq
    hardware_spi
    hardware_pwm
    hardware_clocks
)

# 標準入出力設定（USB CDC 経由でシリアルデバッグ出力）
pico_enable_stdio_usb(RP2350_SOUND_Test 1)
pico_enable_stdio_uart(RP2350_SOUND_Test 0)

# UF2 / BIN / HEX ファイルの生成
pico_add_extra_outputs(RP2350_SOUND_Test)
