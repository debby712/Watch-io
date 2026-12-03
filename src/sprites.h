#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>

extern LGFX_Sprite canvas;

// 0=透明, 1=深棕/深色輪廓與五官, 2=主色, 3=次色/斑紋/腮紅, 4=亮色/胸毛/眼亮點
static const int CAT_VARIANT_COUNT = 3;
static const int DOG_VARIANT_COUNT = 3;
static const int LIFTER_VARIANT_COUNT = 2;
// 貓 Variant 0: 灰黑貓配白胸與黃眼
const uint8_t CAT_PIXEL_16_V0[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {0, 1, 2, 3, 1, 0, 0, 0, 0, 0, 0, 1, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 4, 4, 1, 2, 2, 2, 2, 1, 4, 4, 2, 2, 1},
    {1, 2, 2, 4, 1, 1, 2, 3, 3, 2, 1, 1, 4, 2, 2, 1},
    {1, 2, 3, 2, 2, 2, 2, 1, 1, 2, 2, 2, 3, 2, 2, 1},
    {0, 1, 2, 2, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 4, 4, 2, 2, 4, 4, 2, 2, 1, 1, 0},
    {0, 0, 1, 2, 2, 2, 4, 2, 2, 4, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0},
    {0, 0, 0, 1, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 貓 Variant 1: 棕虎斑長毛貓（參考右上長毛貓風格）
const uint8_t CAT_PIXEL_16_V1[16][16] = {
    {0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0},
    {0, 1, 2, 1, 3, 1, 0, 0, 0, 0, 1, 3, 1, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2, 1, 0},
    {1, 3, 2, 3, 2, 2, 2, 3, 3, 2, 2, 2, 3, 2, 3, 1},
    {1, 2, 2, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 1},
    {1, 2, 3, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 3, 2, 1},
    {0, 1, 2, 2, 3, 2, 2, 2, 2, 2, 2, 3, 2, 2, 1, 0},
    {0, 0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1, 0, 0},
    {0, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 1, 0},
    {1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1},
    {1, 2, 3, 2, 2, 2, 4, 4, 4, 4, 2, 2, 2, 3, 2, 1},
    {1, 2, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 1},
    {0, 1, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 貓 Variant 2: 白底灰斑紋貓（參考右下貓風格）
const uint8_t CAT_PIXEL_16_V2[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {0, 1, 2, 3, 1, 0, 0, 0, 0, 0, 0, 1, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 4, 2, 2, 4, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 1, 4, 2, 2, 2, 2, 2, 2, 4, 1, 2, 2, 1},
    {1, 2, 3, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 3, 2, 1},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1, 0, 0},
    {0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1, 0},
    {1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1},
    {1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1},
    {0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 0},
    {0, 0, 1, 1, 4, 4, 4, 1, 1, 4, 4, 2, 2, 1, 0, 0},
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 狗 Variant 0: 三色垂耳小狗（參考左上小狗風格）
const uint8_t DOG_PIXEL_16_V0[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 2, 4, 4, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 2, 4, 4, 4, 4, 2, 2, 2, 1, 0, 0},
    {0, 1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 0},
    {1, 2, 2, 1, 1, 4, 4, 4, 4, 4, 4, 1, 1, 2, 2, 1},
    {1, 2, 2, 2, 2, 4, 4, 1, 1, 4, 4, 2, 2, 2, 2, 1},
    {1, 2, 2, 3, 2, 4, 4, 4, 4, 4, 4, 2, 3, 2, 2, 1},
    {0, 1, 2, 3, 1, 4, 4, 4, 4, 4, 4, 1, 3, 2, 1, 0},
    {0, 0, 1, 1, 2, 4, 4, 4, 4, 4, 4, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 4, 4, 4, 4, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 2, 2, 4, 4, 2, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 2, 4, 4, 2, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 1, 4, 4, 1, 1, 1, 1, 4, 4, 1, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 狗 Variant 1: 赤柴犬（參考上方柴犬風格）
const uint8_t DOG_PIXEL_16_V1[16][16] = {
    {0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 4, 1, 0, 0, 0, 0, 1, 4, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 0, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 2, 1, 0},
    {0, 1, 3, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 3, 1, 0},
    {0, 0, 1, 2, 4, 4, 1, 3, 3, 1, 4, 4, 2, 1, 0, 0},
    {0, 0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1, 0, 0},
    {0, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 1, 1},
    {0, 1, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 1, 4},
    {0, 1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 1},
    {0, 1, 2, 2, 2, 2, 2, 4, 4, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 4, 4, 1, 0, 0, 1, 4, 4, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 狗 Variant 2: 淺棕巴哥犬（參考左下巴哥犬風格）
const uint8_t DOG_PIXEL_16_V2[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 3, 2, 2, 2, 2, 2, 2, 2, 2, 3, 1, 0, 0},
    {0, 1, 3, 3, 2, 1, 1, 2, 2, 1, 1, 2, 3, 3, 1, 0},
    {0, 1, 3, 2, 1, 4, 1, 2, 2, 1, 4, 1, 2, 3, 1, 0},
    {0, 0, 1, 3, 1, 1, 3, 3, 3, 3, 1, 1, 3, 1, 0, 0},
    {0, 0, 1, 2, 2, 3, 3, 1, 1, 3, 3, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 2, 3, 3, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 4},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 重繪人物（Lifter）：暖系像素風、運動背心、深色輪廓與高光
const uint8_t LIFTER_PIXEL_16[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 4, 2, 2, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 4, 1, 1, 4, 4, 4, 4, 1, 1, 4, 1, 0, 0},
    {0, 0, 1, 4, 1, 1, 4, 4, 4, 4, 1, 1, 4, 1, 0, 0},
    {0, 0, 1, 3, 4, 4, 4, 1, 1, 4, 4, 4, 3, 1, 0, 0},
    {0, 0, 0, 1, 1, 4, 4, 4, 4, 4, 4, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 1, 0, 0},
    {0, 1, 2, 2, 1, 3, 4, 3, 3, 4, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 0, 1, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 4, 4, 1, 0, 0, 1, 4, 4, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0}};
// Lifter Variant 0: 健身人物（原 LIFTER_PIXEL_16）
const uint8_t LIFTER_PIXEL_16_V0[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 4, 2, 2, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 4, 1, 1, 4, 4, 4, 4, 1, 1, 4, 1, 0, 0},
    {0, 0, 1, 4, 1, 1, 4, 4, 4, 4, 1, 1, 4, 1, 0, 0},
    {0, 0, 1, 3, 4, 4, 4, 1, 1, 4, 4, 4, 3, 1, 0, 0},
    {0, 0, 0, 1, 1, 4, 4, 4, 4, 4, 4, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 1, 0, 0},
    {0, 1, 2, 2, 1, 3, 4, 3, 3, 4, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 0, 1, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 4, 4, 1, 0, 0, 1, 4, 4, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0}};

// Lifter Variant 1: 圓耳棕熊（暖系像素風、深棕描邊、淺米吻部與肚肚、粉紅腮紅）
const uint8_t LIFTER_PIXEL_16_V1[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {0, 1, 2, 4, 1, 1, 1, 1, 1, 1, 1, 1, 4, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 1},
    {1, 2, 3, 2, 2, 2, 4, 1, 1, 4, 2, 2, 2, 3, 2, 1},
    {0, 1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 4, 4, 4, 4, 2, 2, 2, 1, 0, 0},
    {0, 1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 0},
    {1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1},
    {1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1},
    {0, 1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

#define LIFTER_PIXEL_16 LIFTER_PIXEL_16_V0

// ==========================================
// 食物 8x8 像素圖示
// ==========================================
const uint8_t CAN_PIXEL_8[8][8] = {
    {0, 1, 1, 1, 1, 1, 1, 0},
    {1, 3, 3, 3, 3, 3, 3, 1},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 3, 3, 3, 3, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 3, 3, 3, 3, 3, 3, 1},
    {0, 1, 1, 1, 1, 1, 1, 0}};

const uint8_t SALMON_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 0, 1, 1, 0},
    {0, 0, 1, 1, 1, 2, 2, 1},
    {0, 1, 2, 3, 2, 2, 3, 1},
    {1, 2, 2, 3, 2, 3, 2, 1},
    {1, 2, 2, 3, 2, 2, 3, 1},
    {0, 1, 2, 2, 2, 2, 2, 1},
    {0, 0, 1, 1, 1, 2, 2, 1},
    {0, 0, 0, 0, 0, 1, 1, 0}};

const uint8_t MILK_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 0}};

const uint8_t PROTEIN_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 0}};

const uint8_t STEAK_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 2, 2, 3, 1, 0},
    {1, 2, 2, 3, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 3, 2, 2, 3, 2, 1},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t CHICKEN_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 0, 0, 0},
    {0, 1, 2, 2, 2, 1, 0, 0},
    {1, 2, 2, 3, 2, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 3, 1},
    {0, 1, 2, 2, 3, 3, 1, 0},
    {0, 0, 1, 1, 3, 3, 0, 0},
    {0, 0, 0, 0, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t BANANA_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 1, 3, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 3, 1, 0},
    {0, 1, 2, 2, 3, 1, 0, 0},
    {0, 1, 2, 3, 1, 0, 0, 0},
    {1, 2, 3, 1, 0, 0, 0, 0},
    {1, 3, 1, 0, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0}};

// ==========================================
// 道具 / 健身器材 8x8 像素圖示
// ==========================================
const uint8_t BELL_PIXEL_8[8][8] = {
    {0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 0, 1, 3, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0}};

const uint8_t BALL_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 3, 2, 2, 1, 0},
    {1, 2, 3, 2, 2, 2, 2, 1},
    {1, 2, 2, 2, 3, 2, 2, 1},
    {1, 2, 2, 3, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 3, 1},
    {0, 1, 2, 2, 2, 3, 1, 0},
    {0, 0, 1, 1, 1, 1, 0, 0}};

const uint8_t TEASER_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 0, 3, 2, 0},
    {0, 0, 0, 0, 3, 2, 3, 1},
    {0, 0, 0, 0, 1, 3, 1, 0},
    {0, 0, 0, 1, 2, 1, 0, 0},
    {0, 0, 1, 2, 1, 0, 0, 0},
    {0, 1, 2, 1, 0, 0, 0, 0},
    {1, 2, 1, 0, 0, 0, 0, 0},
    {1, 1, 0, 0, 0, 0, 0, 0}};

const uint8_t WHEEL_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 1, 1, 2, 1, 0},
    {1, 2, 1, 3, 3, 1, 2, 1},
    {1, 1, 3, 2, 2, 3, 1, 1},
    {1, 1, 3, 2, 2, 3, 1, 1},
    {1, 2, 1, 3, 3, 1, 2, 1},
    {0, 1, 2, 1, 1, 2, 1, 0},
    {0, 0, 1, 1, 1, 1, 0, 0}};

const uint8_t DUMBELL_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 0, 0, 0, 0, 1, 1},
    {1, 2, 1, 0, 0, 1, 2, 1},
    {1, 2, 1, 1, 1, 1, 2, 1},
    {1, 2, 1, 3, 3, 1, 2, 1},
    {1, 2, 1, 0, 0, 1, 2, 1},
    {1, 1, 0, 0, 0, 0, 1, 1},
    {0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t KETTLE_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 0, 0, 2, 1, 0},
    {0, 1, 1, 0, 0, 1, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {1, 2, 2, 3, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 3, 2, 1},
    {0, 1, 1, 1, 1, 1, 1, 0}};

const uint8_t BARBELL_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0, 1, 0},
    {0, 3, 1, 0, 0, 1, 3, 0},
    {1, 3, 2, 1, 1, 2, 3, 1},
    {1, 3, 2, 2, 2, 2, 3, 1},
    {0, 3, 1, 0, 0, 1, 3, 0},
    {0, 1, 0, 0, 0, 0, 1, 0},
    {0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t TREADMILL_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 0, 0, 0, 0},
    {0, 0, 1, 3, 0, 0, 0, 0},
    {0, 0, 1, 2, 0, 0, 0, 0},
    {0, 0, 1, 2, 1, 0, 0, 0},
    {0, 1, 1, 2, 2, 1, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {0, 1, 0, 0, 0, 0, 1, 0}};

const uint8_t BENCH_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 1, 1, 0},
    {1, 2, 2, 3, 3, 2, 2, 1},
    {0, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 0, 0, 0, 0, 1, 0},
    {1, 1, 0, 0, 0, 0, 1, 1}};
inline const uint8_t (*getCatSpriteByVariant(int variant))[16]
{
    int v = ((variant % CAT_VARIANT_COUNT) + CAT_VARIANT_COUNT) % CAT_VARIANT_COUNT;
    if (v == 1)
        return CAT_PIXEL_16_V1;
    if (v == 2)
        return CAT_PIXEL_16_V2;
    return CAT_PIXEL_16_V0;
}

inline const uint8_t (*getDogSpriteByVariant(int variant))[16]
{
    int v = ((variant % DOG_VARIANT_COUNT) + DOG_VARIANT_COUNT) % DOG_VARIANT_COUNT;
    if (v == 1)
        return DOG_PIXEL_16_V1;
    if (v == 2)
        return DOG_PIXEL_16_V2;
    return DOG_PIXEL_16_V0;
}
inline const uint8_t (*getLifterSpriteByVariant(int variant))[16]
{
    int v = ((variant % LIFTER_VARIANT_COUNT) + LIFTER_VARIANT_COUNT) % LIFTER_VARIANT_COUNT;
    if (v == 1)
        return LIFTER_PIXEL_16_V1;
    return LIFTER_PIXEL_16_V0;
}

inline void drawPixelPet16(int cx, int cy, const uint8_t sprite[16][16], int scale,
                           uint16_t mainCol, uint16_t accentCol, uint16_t eyeHiCol,
                           int variant = 0)
{
    int startX = cx - (16 * scale) / 2;
    int startY = cy - (16 * scale) / 2;

    uint16_t outlineCol = canvas.color565(62, 42, 34);
    uint16_t c2 = mainCol;
    uint16_t c3 = accentCol;
    uint16_t c4 = eyeHiCol;

    if (sprite == CAT_PIXEL_16_V0)
    {
        c2 = canvas.color565(98, 102, 110);
        c3 = canvas.color565(235, 155, 175);
        c4 = canvas.color565(245, 248, 252);
    }
    else if (sprite == CAT_PIXEL_16_V1)
    {
        c2 = canvas.color565(184, 126, 78);
        c3 = canvas.color565(132, 82, 46);
        c4 = canvas.color565(248, 238, 224);
    }
    else if (sprite == CAT_PIXEL_16_V2)
    {
        c2 = canvas.color565(174, 166, 158);
        c3 = canvas.color565(240, 158, 174);
        c4 = canvas.color565(252, 248, 244);
    }
    else if (sprite == DOG_PIXEL_16_V0)
    {
        c2 = canvas.color565(82, 62, 52);
        c3 = canvas.color565(235, 146, 72);
        c4 = canvas.color565(252, 248, 242);
    }
    else if (sprite == DOG_PIXEL_16_V1)
    {
        c2 = canvas.color565(228, 148, 76);
        c3 = canvas.color565(245, 168, 178);
        c4 = canvas.color565(255, 248, 238);
    }
    else if (sprite == DOG_PIXEL_16_V2)
    {
        c2 = canvas.color565(214, 176, 128);
        c3 = canvas.color565(126, 86, 58);
        c4 = canvas.color565(255, 255, 255);
    }
    else if (sprite == LIFTER_PIXEL_16_V0)
    {
        outlineCol = canvas.color565(46, 34, 30);
        c2 = canvas.color565(78, 56, 46);
        c3 = canvas.color565(224, 92, 76);
        c4 = canvas.color565(246, 198, 166);
    }
    else if (sprite == LIFTER_PIXEL_16_V1)
    {
        outlineCol = canvas.color565(58, 36, 26);
        c2 = canvas.color565(146, 94, 58);   // 溫暖棕毛
        c3 = canvas.color565(242, 152, 168); // 粉紅腮紅
        c4 = canvas.color565(244, 218, 184); // 淺米吻部、耳內與肚肚
    }
    (void)variant;

    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            uint8_t px = sprite[y][x];
            if (px == 0)
                continue;

            uint16_t col = outlineCol;
            if (px == 2)
                col = c2;
            else if (px == 3)
                col = c3;
            else if (px == 4)
                col = c4;

            canvas.fillRect(startX + x * scale, startY + y * scale, scale, scale, col);
        }
    }
}

inline void drawPixelSprite8(int cx, int cy, const uint8_t sprite[8][8], int scale,
                             uint16_t mainCol, uint16_t accentCol)
{
    int startX = cx - (8 * scale) / 2;
    int startY = cy - (8 * scale) / 2;

    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
            uint8_t px = sprite[y][x];
            if (px == 0)
                continue;

            uint16_t col = TFT_BLACK;
            if (px == 2)
                col = mainCol;
            else if (px == 3)
                col = accentCol;

            canvas.fillRect(startX + x * scale, startY + y * scale, scale, scale, col);
        }
    }
}

inline void drawItemIcon8(int cx, int cy, int itemId, int scale = 3)
{
    switch (itemId)
    {
    case 1:
        drawPixelSprite8(cx, cy, BELL_PIXEL_8, scale, TFT_GOLD, TFT_YELLOW);
        break;
    case 2:
        drawPixelSprite8(cx, cy, BALL_PIXEL_8, scale, TFT_CYAN, TFT_WHITE);
        break;
    case 3:
        drawPixelSprite8(cx, cy, TEASER_PIXEL_8, scale, canvas.color565(185, 115, 65), TFT_PINK);
        break;
    case 4:
        drawPixelSprite8(cx, cy, WHEEL_PIXEL_8, scale, TFT_SKYBLUE, TFT_YELLOW);
        break;
    case 5:
        drawPixelSprite8(cx, cy, DUMBELL_PIXEL_8, scale, TFT_SILVER, TFT_RED);
        break;
    case 6:
        drawPixelSprite8(cx, cy, KETTLE_PIXEL_8, scale, TFT_DARKGREY, TFT_GOLD);
        break;
    case 7:
        drawPixelSprite8(cx, cy, BARBELL_PIXEL_8, scale, TFT_LIGHTGREY, TFT_RED);
        break;
    case 8:
        drawPixelSprite8(cx, cy, TREADMILL_PIXEL_8, scale, TFT_LIGHTGREY, TFT_CYAN);
        break;
    case 9:
        drawPixelSprite8(cx, cy, BENCH_PIXEL_8, scale, canvas.color565(68, 76, 92), TFT_RED);
        break;
    default:
        break;
    }
}

inline void drawFoodIcon8(int cx, int cy, int foodId, int scale = 3)
{
    switch (foodId)
    {
    case 0:
        drawPixelSprite8(cx, cy, CAN_PIXEL_8, scale, canvas.color565(225, 165, 95), TFT_WHITE);
        break;
    case 1:
        drawPixelSprite8(cx, cy, CAN_PIXEL_8, scale, canvas.color565(235, 110, 140), TFT_YELLOW);
        break;
    case 2:
        drawPixelSprite8(cx, cy, SALMON_PIXEL_8, scale, canvas.color565(245, 125, 95), TFT_WHITE);
        break;
    case 3:
        drawPixelSprite8(cx, cy, MILK_PIXEL_8, scale, TFT_WHITE, canvas.color565(105, 185, 245));
        break;
    case 4:
        drawPixelSprite8(cx, cy, PROTEIN_PIXEL_8, scale, canvas.color565(90, 175, 225), TFT_WHITE);
        break;
    case 5:
        drawPixelSprite8(cx, cy, STEAK_PIXEL_8, scale, canvas.color565(215, 75, 65), TFT_PINK);
        break;
    case 6:
        drawPixelSprite8(cx, cy, CHICKEN_PIXEL_8, scale, canvas.color565(235, 195, 130), canvas.color565(150, 90, 45));
        break;
    case 7:
        drawPixelSprite8(cx, cy, BANANA_PIXEL_8, scale, TFT_YELLOW, canvas.color565(140, 90, 35));
        break;
    default:
        break;
    }
}
// ==========================================
// 動作與表情點陣（16x16）：抬手推舉、跑步交替步、開心瞇眼
// ==========================================

// Lifter 舉重/抬手動作幀（雙臂向上伸展）
// Lifter Variant 0 舉重動作幀（健身人物抬手）
const uint8_t LIFTER_LIFT_16_V0[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 4, 2, 2, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 0},
    {1, 4, 1, 4, 1, 1, 4, 4, 4, 4, 1, 1, 4, 1, 4, 1},
    {1, 4, 1, 4, 1, 1, 4, 4, 4, 4, 1, 1, 4, 1, 4, 1},
    {0, 1, 1, 3, 4, 4, 4, 1, 1, 4, 4, 4, 3, 1, 1, 0},
    {0, 0, 0, 1, 1, 4, 4, 4, 4, 4, 4, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 3, 3, 3, 3, 3, 3, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 3, 4, 3, 3, 4, 3, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 3, 3, 3, 3, 3, 3, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 3, 3, 3, 3, 3, 3, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 4, 4, 1, 0, 0, 1, 4, 4, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0}};

// Lifter Variant 1 舉重動作幀（圓耳棕熊雙手高舉）
const uint8_t LIFTER_LIFT_16_V1[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {0, 1, 2, 4, 1, 1, 1, 1, 1, 1, 1, 1, 4, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
    {1, 4, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 4, 1},
    {1, 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 1},
    {0, 1, 3, 2, 2, 2, 4, 1, 1, 4, 2, 2, 2, 3, 1, 0},
    {0, 1, 2, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 4, 4, 4, 4, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 1, 0, 0},
    {0, 0, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 4, 4, 4, 4, 4, 4, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
// ==========================================
// 一次性道具 STEROID 8x8 像素圖示（與其他 Item 風格一致）
// 0=透明, 1=深色輪廓, 2=藥液主色, 3=筒身/高光
// ==========================================
// ==========================================
// 一次性道具 TEST 藥瓶圖示（與 STEROID 相同結構，改為紅色系）
// ==========================================
inline void drawRedSteroidIcon8(int cx, int cy, int scale = 3)
{
    int px = max(1, (scale * 3) / 4);
    int w = 12 * px;
    int h = 16 * px;
    int x0 = cx - w / 2;
    int y0 = cy - h / 2;

    uint16_t outlineCol = canvas.color565(18, 20, 24);
    uint16_t capLight = canvas.color565(245, 225, 228);
    uint16_t capMid = canvas.color565(210, 155, 162);
    uint16_t capShadow = canvas.color565(165, 95, 105);
    uint16_t redLiquid = canvas.color565(224, 46, 58);
    uint16_t labelBg = canvas.color565(250, 244, 245);
    uint16_t labelLine = canvas.color565(196, 118, 128);

    // 瓶蓋（y: 0..4）
    canvas.fillRoundRect(x0 + 2 * px, y0 + 0 * px, 8 * px, 5 * px, 2 * px, outlineCol);
    canvas.fillRoundRect(x0 + 3 * px, y0 + 1 * px, 6 * px, 3 * px, px, capLight);
    canvas.fillRect(x0 + 5 * px, y0 + 2 * px, 2 * px, px, capShadow);

    // 瓶身外框與玻璃底色（y: 5..15）
    canvas.fillRoundRect(x0 + 1 * px, y0 + 5 * px, 10 * px, 11 * px, 2 * px, outlineCol);
    canvas.fillRoundRect(x0 + 2 * px, y0 + 6 * px, 8 * px, 9 * px, px, capMid);
    canvas.fillRect(x0 + 3 * px, y0 + 6 * px, 5 * px, 3 * px, capLight);

    // 紅色藥液層（上方液面 + 底部液面）
    canvas.fillRect(x0 + 2 * px, y0 + 8 * px, 8 * px, 2 * px, redLiquid);
    canvas.fillRect(x0 + 3 * px, y0 + 13 * px, 6 * px, 2 * px, redLiquid);

    // 白色藥瓶標籤與條紋
    canvas.fillRect(x0 + 2 * px, y0 + 10 * px, 8 * px, 3 * px, labelBg);
    canvas.fillRect(x0 + 3 * px, y0 + 10 * px, 2 * px, px, labelLine);
    canvas.fillRect(x0 + 6 * px, y0 + 10 * px, px, px, labelLine);
    canvas.fillRect(x0 + 8 * px, y0 + 10 * px, px, px, labelLine);
    canvas.fillRect(x0 + 3 * px, y0 + 12 * px, 3 * px, px, labelLine);
    canvas.fillRect(x0 + 8 * px, y0 + 12 * px, px, px, labelLine);
}

// ==========================================
// 一次性道具 STEROID 藥瓶圖示（參考圖一：單一藥瓶、薄荷綠藥液與標籤）
// ==========================================
inline void drawSteroidIcon8(int cx, int cy, int scale = 3)
{
    // 基準尺寸為 12x16 像素，依 scale 等比縮放並置中於 (cx, cy)
    int px = max(1, (scale * 3) / 4);
    int w = 12 * px;
    int h = 16 * px;
    int x0 = cx - w / 2;
    int y0 = cy - h / 2;

    uint16_t outlineCol = canvas.color565(18, 20, 24);
    uint16_t glassLight = canvas.color565(234, 242, 248);
    uint16_t glassMid = canvas.color565(182, 200, 214);
    uint16_t capShadow = canvas.color565(146, 166, 180);
    uint16_t mintCol = canvas.color565(82, 198, 158);
    uint16_t labelBg = canvas.color565(246, 249, 252);
    uint16_t labelLine = canvas.color565(154, 178, 196);

    // 瓶蓋（y: 0..4）
    canvas.fillRoundRect(x0 + 2 * px, y0 + 0 * px, 8 * px, 5 * px, 2 * px, outlineCol);
    canvas.fillRoundRect(x0 + 3 * px, y0 + 1 * px, 6 * px, 3 * px, px, glassLight);
    canvas.fillRect(x0 + 5 * px, y0 + 2 * px, 2 * px, px, capShadow);

    // 瓶身外框與玻璃底色（y: 5..15）
    canvas.fillRoundRect(x0 + 1 * px, y0 + 5 * px, 10 * px, 11 * px, 2 * px, outlineCol);
    canvas.fillRoundRect(x0 + 2 * px, y0 + 6 * px, 8 * px, 9 * px, px, glassMid);
    canvas.fillRect(x0 + 3 * px, y0 + 6 * px, 5 * px, 3 * px, glassLight);

    // 薄荷綠藥液層（上方液面 + 底部液面）
    canvas.fillRect(x0 + 2 * px, y0 + 8 * px, 8 * px, 2 * px, mintCol);
    canvas.fillRect(x0 + 3 * px, y0 + 13 * px, 6 * px, 2 * px, mintCol);

    // 白色藥瓶標籤與條紋
    canvas.fillRect(x0 + 2 * px, y0 + 10 * px, 8 * px, 3 * px, labelBg);
    canvas.fillRect(x0 + 3 * px, y0 + 10 * px, 2 * px, px, labelLine);
    canvas.fillRect(x0 + 6 * px, y0 + 10 * px, px, px, labelLine);
    canvas.fillRect(x0 + 8 * px, y0 + 10 * px, px, px, labelLine);
    canvas.fillRect(x0 + 3 * px, y0 + 12 * px, 3 * px, px, labelLine);
    canvas.fillRect(x0 + 8 * px, y0 + 12 * px, px, px, labelLine);
}
// 跑步/跳動步態幀（只讓底部腳掌交替，不影響頭部與花紋）
inline void buildRunStepSprite16(const uint8_t src[16][16], uint8_t dst[16][16], int frame)
{
    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            dst[y][x] = src[y][x];
        }
    }

    bool odd = (frame % 2 == 1);
    for (int y = 12; y <= 14; y++)
    {
        for (int x = 1; x <= 7; x++)
        {
            int sy = odd ? (y - 1) : y;
            dst[y][x] = (sy >= 12 && sy <= 14) ? src[sy][x] : 0;
        }
        for (int x = 8; x <= 14; x++)
        {
            int sy = odd ? y : (y - 1);
            dst[y][x] = (sy >= 12 && sy <= 14) ? src[sy][x] : 0;
        }
    }
}

inline const uint8_t (*getAnimatedSprite16(int type, int variant, const char *actionStr, int activeItem, int frame))[16]
{
    static uint8_t workBuf[16][16];

    const uint8_t (*baseSprite)[16] = nullptr;
    if (type == 1)
        baseSprite = getDogSpriteByVariant(variant);
    else if (type == 2)
        baseSprite = getLifterSpriteByVariant(variant);
    else
        baseSprite = getCatSpriteByVariant(variant);

    if (actionStr != nullptr && strcmp(actionStr, "PLAY") == 0)
    {
        // 舉重器材 (5: Shoulder Press, 6: Kettle, 7: Barbell)
        if (type == 2 && (activeItem == 5 || activeItem == 6 || activeItem == 7 || activeItem == 9))
        {
            int v = ((variant % LIFTER_VARIANT_COUNT) + LIFTER_VARIANT_COUNT) % LIFTER_VARIANT_COUNT;
            if (frame % 2 == 1)
            {
                return (v == 1) ? LIFTER_LIFT_16_V1 : LIFTER_LIFT_16_V0;
            }
            return baseSprite;
        }
        // 跑步機或滾輪 (4, 8)：每幀交替步態
        if (activeItem == 4 || activeItem == 8)
        {
            buildRunStepSprite16(baseSprite, workBuf, frame);
            return workBuf;
        }
    }

    return baseSprite;
}

// 改用 type + variant 決定配色，避免切換動作幀時變色
inline void drawPixelPet16(int cx, int cy, const uint8_t sprite[16][16], int scale,
                           uint16_t mainCol, uint16_t accentCol, uint16_t eyeHiCol,
                           int variant = 0, int type = -1)
{
    int startX = cx - (16 * scale) / 2;
    int startY = cy - (16 * scale) / 2;

    uint16_t outlineCol = canvas.color565(62, 42, 34);
    uint16_t c2 = mainCol;
    uint16_t c3 = accentCol;
    uint16_t c4 = eyeHiCol;

    // 向下相容：若未傳 type，從舊指標推斷
    if (type < 0)
    {
        if (sprite == CAT_PIXEL_16_V0 || sprite == CAT_PIXEL_16_V1 || sprite == CAT_PIXEL_16_V2)
            type = 0;
        else if (sprite == DOG_PIXEL_16_V0 || sprite == DOG_PIXEL_16_V1 || sprite == DOG_PIXEL_16_V2)
            type = 1;
        else if (sprite == LIFTER_PIXEL_16_V0 || sprite == LIFTER_PIXEL_16_V1 ||
                 sprite == LIFTER_LIFT_16_V0 || sprite == LIFTER_LIFT_16_V1)
            type = 2;
    }

    if (type == 0)
    {
        int v = ((variant % CAT_VARIANT_COUNT) + CAT_VARIANT_COUNT) % CAT_VARIANT_COUNT;
        if (v == 0)
        {
            c2 = canvas.color565(98, 102, 110);
            c3 = canvas.color565(235, 155, 175);
            c4 = canvas.color565(245, 248, 252);
        }
        else if (v == 1)
        {
            c2 = canvas.color565(184, 126, 78);
            c3 = canvas.color565(132, 82, 46);
            c4 = canvas.color565(248, 238, 224);
        }
        else
        {
            c2 = canvas.color565(174, 166, 158);
            c3 = canvas.color565(240, 158, 174);
            c4 = canvas.color565(252, 248, 244);
        }
    }
    else if (type == 1)
    {
        int v = ((variant % DOG_VARIANT_COUNT) + DOG_VARIANT_COUNT) % DOG_VARIANT_COUNT;
        if (v == 0)
        {
            c2 = canvas.color565(82, 62, 52);
            c3 = canvas.color565(235, 146, 72);
            c4 = canvas.color565(252, 248, 242);
        }
        else if (v == 1)
        {
            c2 = canvas.color565(228, 148, 76);
            c3 = canvas.color565(245, 168, 178);
            c4 = canvas.color565(255, 248, 238);
        }
        else
        {
            c2 = canvas.color565(214, 176, 128);
            c3 = canvas.color565(126, 86, 58);
            c4 = canvas.color565(255, 255, 255);
        }
    }
    else if (type == 2)
    {
        int v = ((variant % LIFTER_VARIANT_COUNT) + LIFTER_VARIANT_COUNT) % LIFTER_VARIANT_COUNT;
        if (v == 0)
        {
            outlineCol = canvas.color565(46, 34, 30);
            c2 = canvas.color565(78, 56, 46);
            c3 = canvas.color565(224, 92, 76);
            c4 = canvas.color565(246, 198, 166);
        }
        else
        {
            outlineCol = canvas.color565(58, 36, 26);
            c2 = canvas.color565(146, 94, 58);
            c3 = canvas.color565(242, 152, 168);
            c4 = canvas.color565(244, 218, 184);
        }
    }

    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            uint8_t px = sprite[y][x];
            if (px == 0)
                continue;

            uint16_t col = outlineCol;
            if (px == 2)
                col = c2;
            else if (px == 3)
                col = c3;
            else if (px == 4)
                col = c4;

            canvas.fillRect(startX + x * scale, startY + y * scale, scale, scale, col);
        }
    }
}