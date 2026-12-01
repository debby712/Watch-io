#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>

extern LGFX_Sprite canvas;

// 0=透明, 1=深色輪廓/五官, 2=主色, 3=陰影/腮紅/耳內, 4=眼亮點
const uint8_t DOG_PIXEL_16[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {1, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 4, 1, 2, 2, 1, 4, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 1, 1, 2, 2, 1, 1, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 2, 2, 1, 1, 2, 2, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 2, 1, 2, 2, 1, 2, 2, 1, 2, 2, 1},
    {0, 1, 2, 1, 2, 3, 3, 3, 3, 3, 3, 2, 1, 2, 1, 0},
    {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 3, 3, 2, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t CAT_PIXEL_16[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {0, 1, 2, 3, 1, 0, 0, 0, 0, 0, 0, 1, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 2, 4, 1, 2, 2, 2, 2, 1, 4, 2, 2, 2, 1},
    {1, 2, 2, 2, 1, 1, 2, 3, 3, 2, 1, 1, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 2, 2, 1},
    {0, 1, 2, 2, 3, 3, 1, 2, 2, 1, 3, 3, 2, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 1, 0},
    {0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 3, 1, 1, 1, 1, 1, 3, 3, 3, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t LIFTER_PIXEL_16[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 2, 4, 1, 2, 2, 2, 2, 1, 4, 2, 1, 0, 0},
    {0, 0, 1, 2, 1, 1, 2, 2, 2, 2, 1, 1, 2, 1, 0, 0},
    {0, 0, 1, 3, 2, 2, 2, 1, 1, 2, 2, 2, 3, 1, 0, 0},
    {0, 0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 1, 0, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 0, 1, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 4, 4, 1, 0, 0, 1, 4, 4, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0}};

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
    {0, 1, 1, 0, 0, 1, 1, 0},
    {1, 2, 2, 1, 1, 2, 2, 1},
    {1, 2, 3, 2, 2, 3, 2, 1},
    {1, 2, 2, 3, 3, 2, 2, 1},
    {1, 2, 2, 1, 1, 2, 2, 1},
    {0, 1, 1, 0, 0, 1, 1, 0},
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

inline void drawPixelPet16(int cx, int cy, const uint8_t sprite[16][16], int scale,
                           uint16_t mainCol, uint16_t accentCol, uint16_t eyeHiCol)
{
    int startX = cx - (16 * scale) / 2;
    int startY = cy - (16 * scale) / 2;

    uint16_t skinCol = canvas.color565(245, 198, 168);
    uint16_t catWhiteCol = canvas.color565(255, 255, 255);
    uint16_t catPinkCol = canvas.color565(255, 182, 193);
    uint16_t catBlueEyeCol = canvas.color565(64, 164, 223);

    bool isCat = (sprite == CAT_PIXEL_16);

    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            uint8_t px = sprite[y][x];
            if (px == 0)
                continue;

            uint16_t col = TFT_BLACK;
            if (px == 2)
            {
                col = isCat ? catWhiteCol : mainCol;
            }
            else if (px == 3)
            {
                col = isCat ? catPinkCol : accentCol;
            }
            else if (px == 4)
            {
                col = isCat ? catBlueEyeCol : eyeHiCol;
            }
            else if (px == 5)
            {
                col = skinCol;
            }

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

// 依道具 ID 繪製 8x8 圖樣（1..4 動物專屬，5..8 Lifter 專屬）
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
    default:
        break;
    }
}

// 依食物 ID 繪製 8x8 圖樣（0..3 動物專屬，4..7 Lifter 專屬）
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