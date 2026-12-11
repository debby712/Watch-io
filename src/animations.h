#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include "sprites.h"
#include "evolution.h"

extern int selectedFoodType;
extern int activePlayItem;
extern PetData myPet;

// 依 activePlayItem (1..9) 與 animFrame (0..3) 計算角色位移
inline void getItemMotionOffsets(int itemId, int frame, int &petDx, int &petDy)
{
    petDx = 0;
    petDy = 0;
    if (itemId <= 0)
        return;

    if (itemId == 5 || itemId == 6 || itemId == 7 || itemId == 9)
    {
        petDy = (frame % 2 == 1) ? -3 : 3;
        petDx = ((frame / 2) % 2 == 0) ? -1 : 1;
    }
    else if (itemId == 8 || itemId == 4)
    {
        petDy = (frame % 2 == 0) ? -5 : -1;
        petDx = ((frame % 4) < 2) ? -2 : 2;
    }
    else
    {
        petDy = (frame == 1 || frame == 2) ? -6 : 0;
        petDx = (frame == 1) ? 4 : (frame == 3) ? -4
                                                : 0;
    }
}

// 8x8 像素愛心
inline void drawPixelHeart8(int cx, int cy, int scale, uint16_t fillCol, uint16_t hiCol)
{
    static const uint8_t HEART_8[8][8] = {
        {0, 1, 1, 0, 0, 1, 1, 0},
        {1, 2, 3, 1, 1, 2, 2, 1},
        {1, 2, 2, 2, 2, 2, 2, 1},
        {1, 2, 2, 2, 2, 2, 2, 1},
        {0, 1, 2, 2, 2, 2, 1, 0},
        {0, 0, 1, 2, 2, 1, 0, 0},
        {0, 0, 0, 1, 1, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0}};

    drawPixelSprite8(cx, cy, HEART_8, scale, fillCol, hiCol);
}

// 繪製山洞場景背景
inline void drawCaveNapBackground(int cx, int cy)
{
    int w = canvas.width();
    int h = canvas.height();
    if (w <= 0 || h <= 0)
    {
        w = 240;
        h = 280;
    }

    uint16_t caveBg = canvas.color565(24, 22, 32);
    uint16_t rockDark = canvas.color565(42, 38, 52);
    uint16_t rockMid = canvas.color565(64, 58, 76);
    uint16_t rockHi = canvas.color565(88, 80, 102);
    uint16_t floorDark = canvas.color565(34, 32, 44);
    uint16_t floorEdge = canvas.color565(74, 68, 88);

    canvas.fillScreen(caveBg);

    int wallH = max(28, h / 5);
    canvas.fillRect(0, 0, w, wallH, rockDark);
    for (int x = 0; x < w; x += 12)
    {
        int archDrop = ((x - cx) * (x - cx)) / max(1, (w * w) / 32);
        int topRockH = max(10, wallH - min(wallH - 8, archDrop));
        canvas.fillRect(x, 0, 12, topRockH, rockMid);
        canvas.fillRect(x + 2, max(0, topRockH - 4), 8, 4, rockHi);
    }

    int sideW = max(14, w / 12);
    canvas.fillRect(0, 0, sideW, h, rockDark);
    canvas.fillRect(w - sideW, 0, sideW, h, rockDark);
    canvas.fillRect(sideW - 3, wallH, 3, h - wallH, rockMid);
    canvas.fillRect(w - sideW, wallH, 3, h - wallH, rockMid);

    int groundTop = min(h - 42, cy + 44);
    canvas.fillRect(0, groundTop, w, h - groundTop, floorDark);
    canvas.drawFastHLine(0, groundTop, w, floorEdge);
}

// 繪製一顆像素階梯式 "Z"
static inline void drawPixelLetterZ(int x, int y, int s, uint16_t col)
{
    int px = max(1, s);
    canvas.fillRect(x, y, 4 * px, px, col);
    canvas.fillRect(x + 2 * px, y + px, px, px, col);
    canvas.fillRect(x + px, y + 2 * px, px, px, col);
    canvas.fillRect(x, y + 3 * px, 4 * px, px, col);
}

// Napping Animation：上方飄動的紫藕色像素 Z 與倒數計時
inline void drawNapZzzAnimation(int cx, int cy, int frame, unsigned long remainingMs)
{
    uint16_t zDeep = canvas.color565(138, 108, 164);
    uint16_t zMid = canvas.color565(162, 136, 186);
    uint16_t zLight = canvas.color565(188, 168, 208);
    uint16_t zFaint = canvas.color565(212, 202, 224);

    int step = frame % 4;
    int lift = step * 4;

    drawPixelLetterZ(cx - 24 - step * 2, cy - 34 - lift, 2, zMid);
    drawPixelLetterZ(cx - 6 + (step % 2) * 2, cy - 48 - lift, 3, zDeep);
    drawPixelLetterZ(cx + 18 + step, cy - 38 - lift, 2, zLight);
    drawPixelLetterZ(cx + 34 + step * 2, cy - 54 - lift, 2, zFaint);

    unsigned long totalSec = (remainingMs + 999UL) / 1000UL;
    unsigned int mins = totalSec / 60UL;
    unsigned int secs = totalSec % 60UL;

    char buf[24];
    snprintf(buf, sizeof(buf), "NAP %02u:%02u", mins, secs);

    canvas.fillRoundRect(cx - 38, 8, 76, 18, 5, canvas.color565(28, 25, 38));
    canvas.drawRoundRect(cx - 38, 8, 76, 18, 5, zLight);
    canvas.setTextSize(1);
    canvas.setTextColor(zFaint);
    canvas.setCursor(cx - 28, 13);
    canvas.print(buf);
}

// 完整 Napping 場景：山洞背景 + 趴睡熊 + ZZZ 動畫
inline void drawNapScene(int cx, int cy, int frame, float extraScale = 1.0f, unsigned long remainingMs = NAP_DURATION_MS)
{
    drawCaveNapBackground(cx, cy);

    int breatheDy = (frame % 2 == 0) ? 0 : 1;
    int pxSize = max(3, (int)lroundf(5.0f * extraScale));
    int bearCy = cy + 6;

    drawBearNapSprite32(cx, bearCy, pxSize, breatheDy);
    drawNapZzzAnimation(cx, bearCy - 22, frame, remainingMs);
}

// 一次性道具 STEROID 使用動畫
inline void drawSteroidUseAnimation(int cx, int cy, int frame)
{
    int step = frame % 4;
    int bottleX = cx + 46 - (step * 4);
    int bottleY = cy - 26 + ((step % 2 == 0) ? -4 : 4);

    uint16_t mintCol = canvas.color565(82, 198, 158);

    drawSteroidIcon8(bottleX, bottleY, 4);

    int ringR = 26 + step * 7;
    canvas.drawCircle(cx, cy, ringR, (step % 2 == 0) ? mintCol : TFT_YELLOW);

    for (int i = 0; i < 4; i++)
    {
        int px = cx + ((i % 2 == 0) ? -1 : 1) * (24 + step * 6 + i * 3);
        int py = cy - 18 - step * 5 - i * 4;
        canvas.fillRect(px, py, 4, 4, (i % 2 == 0) ? mintCol : TFT_YELLOW);
    }

    canvas.fillRoundRect(cx - 38, cy - 68 - step * 2, 76, 16, 5, canvas.color565(18, 34, 48));
    canvas.drawRoundRect(cx - 38, cy - 68 - step * 2, 76, 16, 5, mintCol);
    canvas.setTextSize(1);
    canvas.setTextColor(mintCol);
    canvas.setCursor(cx - 26, cy - 64 - step * 2);
    canvas.print("STAGE UP!");
}

// 一次性道具 TONIC 使用動畫
inline void drawTonicUseAnimation(int cx, int cy, int frame)
{
    int step = frame % 4;
    int bottleX = cx + 44 - (step * 3);
    int bottleY = cy - 30 + ((step % 2 == 0) ? -4 : 4);

    uint16_t tonicBlue = canvas.color565(46, 152, 245);
    uint16_t tonicLight = canvas.color565(152, 222, 255);
    uint16_t capSilver = canvas.color565(216, 226, 238);

    canvas.fillRoundRect(bottleX - 7, bottleY - 10, 14, 20, 3, tonicBlue);
    canvas.drawRoundRect(bottleX - 7, bottleY - 10, 14, 20, 3, tonicLight);
    canvas.fillRect(bottleX - 4, bottleY - 14, 8, 4, capSilver);
    canvas.fillRect(bottleX - 4, bottleY - 2, 8, 6, TFT_WHITE);

    int dropX = bottleX - 10 - (step * 3);
    int dropY = bottleY + 4 + (step * 6);
    canvas.fillCircle(dropX, dropY, 3, tonicLight);

    int ringR = 24 + step * 6;
    canvas.drawCircle(cx, cy - 6, ringR, (step % 2 == 0) ? tonicBlue : tonicLight);

    for (int i = 0; i < 4; i++)
    {
        int px = cx + ((i % 2 == 0) ? -1 : 1) * (22 + step * 5 + i * 3);
        int py = cy - 22 - step * 4 - i * 3;
        canvas.fillRect(px, py, 4, 4, (i % 2 == 0) ? tonicLight : TFT_YELLOW);
    }
}

// 餵食動畫（食物圖示縮小為 2x 並靠攏角色）
inline void drawEatingFoodAnimation(int cx, int cy, int frame)
{
    int step = frame % 4;
    int foodX = cx + 42 - (step * 4);
    int foodY = cy + 4 + ((step % 2 == 0) ? -3 : 3);

    if (step < 3)
    {
        drawBaseFood32(foodX, foodY, selectedFoodType, 2);
    }
    else
    {
        uint16_t crumbCol = (selectedFoodType == 7)   ? TFT_YELLOW
                            : (selectedFoodType == 3) ? TFT_WHITE
                            : (selectedFoodType == 4) ? TFT_CYAN
                                                      : TFT_ORANGE;
        canvas.fillRect(cx + 34, cy - 10, 4, 4, crumbCol);
        canvas.fillRect(cx + 42, cy + 4, 4, 4, TFT_PINK);
    }
}

// 道具 / 健身器材互動動畫
inline void drawItemInteractionAnimation(int cx, int cy, int itemId, int frame, int itemScale = 1)
{
    int s32 = max(1, itemScale);

    if (itemId == 1)
    {
        bool pressingUp = (frame % 2 == 1);
        int leftDbX = cx - 44;
        int rightDbX = cx + 44;
        int dbY = pressingUp ? (cy - 54) : (cy - 22);

        drawWorkoutById32(leftDbX, dbY, WORKOUT_DUMBBELL);
        drawWorkoutById32(rightDbX, dbY, WORKOUT_DUMBBELL);

        if (pressingUp)
        {
            canvas.drawLine(leftDbX - 18, dbY - 6, leftDbX - 24, dbY - 12, TFT_YELLOW);
            canvas.drawLine(leftDbX - 18, dbY + 4, leftDbX - 25, dbY + 4, TFT_YELLOW);
            canvas.drawLine(rightDbX + 18, dbY - 6, rightDbX + 24, dbY - 12, TFT_YELLOW);
            canvas.drawLine(rightDbX + 18, dbY + 4, rightDbX + 25, dbY + 4, TFT_YELLOW);
        }
    }
    else if (itemId == 2)
    {
        int swingX = (frame == 1) ? -22 : (frame == 3) ? 22
                                                       : ((frame % 2 == 0) ? -14 : 14);
        int swingY = (frame % 2 == 1) ? -34 : -14;
        drawWorkoutById32(cx + swingX, cy + swingY, 6, 3);
    }
    else if (itemId == 3)
    {
        bool pressingUp = (frame % 2 == 1);
        int barY = pressingUp ? (cy - 56) : (cy - 26);

        uint16_t barCol = canvas.color565(205, 214, 224);
        uint16_t barDark = canvas.color565(52, 58, 68);
        uint16_t plateRed = canvas.color565(224, 58, 52);
        uint16_t plateDark = canvas.color565(36, 40, 48);
        uint16_t collarCol = canvas.color565(245, 198, 54);

        canvas.fillRect(cx - 64, barY - 2, 128, 5, barCol);
        canvas.drawFastHLine(cx - 64, barY + 2, 128, barDark);
        canvas.fillRect(cx - 22, barY - 2, 12, 4, barDark);
        canvas.fillRect(cx + 10, barY - 2, 12, 4, barDark);

        canvas.fillRoundRect(cx - 46, barY - 14, 7, 29, 2, plateRed);
        canvas.drawRoundRect(cx - 46, barY - 14, 7, 29, 2, barDark);
        canvas.fillRoundRect(cx - 53, barY - 10, 6, 21, 2, plateDark);
        canvas.fillRect(cx - 57, barY - 4, 3, 9, collarCol);

        canvas.fillRoundRect(cx + 39, barY - 14, 7, 29, 2, plateRed);
        canvas.drawRoundRect(cx + 39, barY - 14, 7, 29, 2, barDark);
        canvas.fillRoundRect(cx + 47, barY - 10, 6, 21, 2, plateDark);
        canvas.fillRect(cx + 54, barY - 4, 3, 9, collarCol);

        if (pressingUp)
        {
            canvas.drawLine(cx - 68, barY - 10, cx - 75, barY - 16, TFT_YELLOW);
            canvas.drawLine(cx + 68, barY - 10, cx + 75, barY - 16, TFT_YELLOW);
        }
    }
    else if (itemId == 4)
    {
        int beltY = cy + 52;
        canvas.fillRoundRect(cx - 56, beltY, 112, 9, 3, canvas.color565(90, 100, 120));
        int offset = (frame * 16) % 82;
        canvas.fillRect(cx - 46 + offset, beltY + 3, 12, 3, TFT_CYAN);
    }
    else if (itemId == 5)
    {
        bool pressingUp = (frame % 2 == 1);
        int barY = pressingUp ? (cy - 54) : (cy - 24);
        int benchY = cy + 36;

        uint16_t barCol = canvas.color565(205, 214, 224);
        uint16_t barDark = canvas.color565(52, 58, 68);
        uint16_t plateRed = canvas.color565(224, 58, 52);
        uint16_t plateDark = canvas.color565(36, 40, 48);
        uint16_t benchPad = canvas.color565(46, 52, 64);
        uint16_t benchTrim = canvas.color565(224, 76, 64);
        uint16_t rackCol = canvas.color565(155, 166, 180);

        canvas.fillRoundRect(cx - 44, benchY, 88, 12, 3, benchPad);
        canvas.drawRoundRect(cx - 44, benchY, 88, 12, 3, barDark);
        canvas.fillRect(cx - 40, benchY + 2, 80, 2, benchTrim);
        canvas.fillRect(cx - 34, benchY + 12, 5, 10, rackCol);
        canvas.fillRect(cx + 29, benchY + 12, 5, 10, rackCol);
        canvas.drawFastHLine(cx - 40, benchY + 22, 16, barDark);
        canvas.drawFastHLine(cx + 24, benchY + 22, 16, barDark);

        canvas.fillRect(cx - 60, barY - 2, 120, 4, barCol);
        canvas.drawFastHLine(cx - 60, barY + 2, 120, barDark);

        canvas.fillRoundRect(cx - 44, barY - 12, 6, 25, 2, plateRed);
        canvas.drawRoundRect(cx - 44, barY - 12, 6, 25, 2, barDark);
        canvas.fillRoundRect(cx - 50, barY - 9, 5, 19, 2, plateDark);

        canvas.fillRoundRect(cx + 38, barY - 12, 6, 25, 2, plateRed);
        canvas.drawRoundRect(cx + 38, barY - 12, 6, 25, 2, barDark);
        canvas.fillRoundRect(cx + 45, barY - 9, 5, 19, 2, plateDark);

        if (pressingUp)
        {
            canvas.drawLine(cx - 64, barY - 8, cx - 71, barY - 14, TFT_YELLOW);
            canvas.drawLine(cx + 64, barY - 8, cx + 71, barY - 14, TFT_YELLOW);
        }
    }
    else if (itemId == 6)
    {
        // 偶數/奇數影格模擬向下蹲與向上推起
        bool drivingUp = (frame % 2 == 1);
        int sledOffsetY = drivingUp ? -14 : 10;

        uint16_t railCol = canvas.color565(130, 142, 158);
        uint16_t railDark = canvas.color565(46, 52, 62);
        uint16_t padCol = canvas.color565(42, 48, 58);
        uint16_t padTrim = canvas.color565(224, 76, 64);
        uint16_t plateRed = canvas.color565(224, 58, 52);
        uint16_t plateDark = canvas.color565(36, 40, 48);

        // 1. 底部踏板與傾斜滑軌支架
        int footY = cy + 48;
        canvas.fillRoundRect(cx - 46, footY, 92, 10, 3, padCol);
        canvas.drawRoundRect(cx - 46, footY, 92, 10, 3, railDark);
        canvas.fillRect(cx - 42, footY + 2, 84, 2, padTrim);

        // 左右傾斜滑軌（由左上往右下斜向延伸至踏板）
        canvas.drawLine(cx - 32, cy - 58, cx - 18, footY, railDark);
        canvas.drawLine(cx - 30, cy - 58, cx - 16, footY, railCol);
        canvas.drawLine(cx + 30, cy - 58, cx + 16, footY, railDark);
        canvas.drawLine(cx + 32, cy - 58, cx + 18, footY, railCol);

        // 2. 隨蹲舉起伏的肩墊與兩側槓片
        int carriageY = cy - 18 + sledOffsetY;
        int carriageXShift = drivingUp ? -4 : 2;

        // 兩側槓片組
        canvas.fillRoundRect(cx - 44 + carriageXShift, carriageY - 10, 7, 24, 2, plateRed);
        canvas.drawRoundRect(cx - 44 + carriageXShift, carriageY - 10, 7, 24, 2, railDark);
        canvas.fillRoundRect(cx - 50 + carriageXShift, carriageY - 7, 5, 18, 2, plateDark);

        canvas.fillRoundRect(cx + 37 + carriageXShift, carriageY - 10, 7, 24, 2, plateRed);
        canvas.drawRoundRect(cx + 37 + carriageXShift, carriageY - 10, 7, 24, 2, railDark);
        canvas.fillRoundRect(cx + 45 + carriageXShift, carriageY - 7, 5, 18, 2, plateDark);

        // 橫桿與左右肩墊
        canvas.fillRect(cx - 36 + carriageXShift, carriageY, 72, 5, railCol);
        canvas.fillRoundRect(cx - 34 + carriageXShift, carriageY - 6, 22, 10, 3, padCol);
        canvas.drawRoundRect(cx - 34 + carriageXShift, carriageY - 6, 22, 10, 3, padTrim);
        canvas.fillRoundRect(cx + 12 + carriageXShift, carriageY - 6, 22, 10, 3, padCol);
        canvas.drawRoundRect(cx + 12 + carriageXShift, carriageY - 6, 22, 10, 3, padTrim);

        // 3. 推起瞬間的發力提示線
        if (drivingUp)
        {
            canvas.drawLine(cx - 56, carriageY - 4, cx - 63, carriageY - 10, TFT_YELLOW);
            canvas.drawLine(cx + 56, carriageY - 4, cx + 63, carriageY - 10, TFT_YELLOW);
        }
    }
}

static uint16_t getCatOverlayMaskColor(int variant)
{
    int v = ((variant % CAT_VARIANT_COUNT) + CAT_VARIANT_COUNT) % CAT_VARIANT_COUNT;
    if (v == 1)
        return canvas.color565(184, 126, 78);
    if (v == 2)
        return canvas.color565(252, 248, 244);
    return canvas.color565(98, 102, 110);
}

inline void drawStageExpressionOverlay(int cx, int cy, int type, int stage,
                                       FaceExpression expr, float scale, int frame)
{
    if (expr == EXPR_NORMAL)
    {
        return;
    }

    int sInt = max(1, (int)lroundf(scale));

    int bearVariant = ((myPet.variant % LIFTER_VARIANT_COUNT) + LIFTER_VARIANT_COUNT) % LIFTER_VARIANT_COUNT;
    if (type == 2 && bearVariant == 1)
    {
        int pxSize = max(2, (int)lroundf(sInt * 0.85f));
        drawBearSpriteExpression32(cx, cy, stage, expr, frame, pxSize);
        return;
    }

    StageVisualStyle stageStyle = getStageVisualStyle(type, stage);

    int topY = cy - (int)lroundf((16.0f * scale) / 2.0f);
    int leftEyeX = cx - (int)lroundf(3.0f * scale);
    int rightEyeX = cx + (int)lroundf(3.0f * scale);
    int eyeY = topY + (int)lroundf(5.0f * scale);
    int mouthY = topY + (int)lroundf(9.0f * scale);

    uint16_t faceBg = (type == 0) ? getCatOverlayMaskColor(myPet.variant)
                      : (type == 2 && myPet.variant == 1)
                          ? ((myPet.hairStage == HAIR_STAGE_BALD) ? canvas.color565(244, 218, 184)
                                                                  : canvas.color565(146, 94, 58))
                          : stageStyle.mainCol;

    canvas.fillRect(leftEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 2, faceBg);
    canvas.fillRect(rightEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 2, faceBg);
    canvas.fillRect(cx - sInt * 2, mouthY - max(1, sInt / 2), sInt * 4, sInt * 2, faceBg);

    if (expr == EXPR_HAPPY)
    {
        canvas.drawLine(leftEyeX - sInt, eyeY + max(1, sInt / 2), leftEyeX, eyeY - max(1, sInt / 2), TFT_BLACK);
        canvas.drawLine(leftEyeX, eyeY - max(1, sInt / 2), leftEyeX + sInt, eyeY + max(1, sInt / 2), TFT_BLACK);
        canvas.drawLine(rightEyeX - sInt, eyeY + max(1, sInt / 2), rightEyeX, eyeY - max(1, sInt / 2), TFT_BLACK);
        canvas.drawLine(rightEyeX, eyeY - max(1, sInt / 2), rightEyeX + sInt, eyeY + max(1, sInt / 2), TFT_BLACK);

        canvas.fillRect(leftEyeX - sInt, eyeY + sInt, sInt, max(1, sInt / 2 + 1), canvas.color565(255, 130, 150));
        canvas.fillRect(rightEyeX, eyeY + sInt, sInt, max(1, sInt / 2 + 1), canvas.color565(255, 130, 150));

        int mouthOpen = (frame % 2 == 0) ? sInt : max(2, sInt / 2 + 1);
        canvas.fillRoundRect(cx - sInt, mouthY, sInt * 2, mouthOpen, 2, TFT_BLACK);
    }
    else if (expr == EXPR_HUNGRY)
    {
        canvas.fillCircle(leftEyeX, eyeY, max(2, sInt / 2 + 1), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, sInt / 2 + 1), TFT_BLACK);
        int wave = (frame % 2 == 0) ? -1 : 1;
        canvas.drawLine(cx - sInt, mouthY, cx, mouthY + wave, TFT_BLACK);
        canvas.drawLine(cx, mouthY + wave, cx + sInt, mouthY - wave, TFT_BLACK);
    }
    else if (expr == EXPR_TIRED)
    {
        canvas.fillRect(leftEyeX - max(1, sInt / 2), eyeY, sInt, max(2, sInt / 2), TFT_BLACK);
        canvas.fillRect(rightEyeX - max(1, sInt / 2), eyeY, sInt, max(2, sInt / 2), TFT_BLACK);
        canvas.drawLine(cx - max(1, sInt / 2), mouthY + max(1, sInt / 2),
                        cx + max(1, sInt / 2), mouthY + max(1, sInt / 2), TFT_BLACK);
    }
    else if (expr == EXPR_SAD_TEARS)
    {
        canvas.fillRect(leftEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 3, faceBg);
        canvas.fillRect(rightEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 3, faceBg);

        canvas.drawLine(leftEyeX - max(1, sInt / 2), eyeY - sInt,
                        leftEyeX + max(1, sInt / 2), eyeY - max(1, sInt / 2), TFT_BLACK);
        canvas.drawLine(rightEyeX - max(1, sInt / 2), eyeY - max(1, sInt / 2),
                        rightEyeX + max(1, sInt / 2), eyeY - sInt, TFT_BLACK);

        canvas.fillCircle(leftEyeX, eyeY, max(2, sInt / 2), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, sInt / 2), TFT_BLACK);

        int tearDrop = (frame % 2 == 0) ? 0 : max(2, sInt / 2 + 1);
        uint16_t tearCol = TFT_CYAN;
        canvas.fillRect(leftEyeX - max(1, sInt / 2), eyeY + max(2, sInt / 2) + tearDrop,
                        max(2, sInt / 2 + 1), max(3, sInt), tearCol);
        canvas.fillRect(rightEyeX, eyeY + max(2, sInt / 2) + tearDrop,
                        max(2, sInt / 2 + 1), max(3, sInt), tearCol);

        canvas.drawLine(cx - max(1, sInt / 2), mouthY + max(1, sInt / 2), cx, mouthY, TFT_BLACK);
        canvas.drawLine(cx, mouthY, cx + max(1, sInt / 2), mouthY + max(1, sInt / 2), TFT_BLACK);
    }
}

inline void drawPetCharacter(int cx, int cy, int type, const String &state, int frame, float extraScale = 1.0f)
{
    unsigned long now = millis();
    if (state == "NAP" || isNappingActive(now))
    {
        drawNapScene(cx, cy, frame, extraScale, getNapRemainingMs(now));
        return;
    }

    int stage = getPetStage();
    int hairStage = getPetHairStage();
    StageVisualStyle style = getStageVisualStyle(type, stage);
    FaceExpression expr = resolveFaceExpression(state, myPet.hunger, myPet.happiness, stage);

    float scaled = style.scale * extraScale;
    int drawScale = max(1, (int)lroundf(scaled));
    int halfSpritePx = (16 * drawScale) / 2;

    int dx = 0, dy = 0;
    if (state == "PLAY" && activePlayItem > 0)
    {
        getItemMotionOffsets(activePlayItem, frame, dx, dy);
    }
    cx += dx;

    int bounce = (frame % 2 == 0) ? 0 : -5;
    if (stage == MAX_STAGE && type != 2)
    {
        bounce = (frame % 2 == 0) ? 0 : -2;
    }
    if (state == "PLAY" || state == "STEROID" || state == "TONIC")
    {
        if (state == "STEROID" || state == "TONIC")
            bounce = (frame % 2 == 0) ? -9 : 2;
        else if (activePlayItem == 3)
            bounce = (frame % 2 == 0) ? -7 : 2;
        else if (activePlayItem == 4 || activePlayItem == 8)
            bounce = (frame % 2 == 0) ? -6 : 1;
        else
            bounce = (frame % 2 == 0) ? -12 : 3;
    }
    if (state == "EAT")
        bounce = (frame % 2 == 0) ? -4 : 2;
    cy += bounce + dy;

    const char *spriteState = (state == "STEROID" || state == "TONIC") ? "PLAY" : state.c_str();
    const uint8_t (*sprite)[16] = getAnimatedSprite16(type, myPet.variant, spriteState, activePlayItem, frame, hairStage);
    drawPixelPet16(cx, cy, sprite, drawScale,
                   style.mainCol, style.accentCol, style.eyeHiCol, myPet.variant, type);
    drawStageExpressionOverlay(cx, cy, type, stage, expr, scaled, frame);

    if (state == "PLAY" && activePlayItem > 0)
    {
        drawItemInteractionAnimation(cx, cy, activePlayItem, frame, 1);
    }

    if (state == "STEROID")
    {
        drawSteroidUseAnimation(cx, cy, frame);
    }

    if (state == "TONIC")
    {
        drawTonicUseAnimation(cx, cy, frame);
    }

    if (state == "EAT")
    {
        drawEatingFoodAnimation(cx, cy, frame);
    }

    if (state == "PET")
    {
        int heartSpreadX = max(44, halfSpritePx + 14);
        int topHeartY = cy - halfSpritePx - 14 - (frame * 3);
        int sideHeartY = cy - halfSpritePx + 4 - (frame * 3);
        drawPixelHeart8(cx - heartSpreadX, sideHeartY, 2, TFT_RED, TFT_PINK);
        drawPixelHeart8(cx + heartSpreadX, sideHeartY + 4, 2, TFT_PINK, TFT_WHITE);
        drawPixelHeart8(cx, topHeartY, 2, TFT_RED, TFT_YELLOW);
    }
}