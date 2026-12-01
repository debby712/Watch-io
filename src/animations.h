#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include "sprites.h"
#include "evolution.h"

extern int selectedFoodType;
extern int activePlayItem;
extern PetData myPet;

// 8x8 像素愛心（供摸摸 PET 與進食/玩耍互動使用）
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

// 餵食動畫（支援全部 8 種食物 foodId 0..7）
inline void drawEatingFoodAnimation(int cx, int cy, int frame)
{
    int step = frame % 4;
    int foodX = cx + 46 - (step * 5);
    int foodY = cy + 6 + ((step % 2 == 0) ? -4 : 4);

    if (step < 3)
    {
        drawFoodIcon8(foodX, foodY, selectedFoodType, 3);
    }
    else
    {
        uint16_t crumbCol = (selectedFoodType == 7)   ? TFT_YELLOW
                            : (selectedFoodType == 3) ? TFT_WHITE
                            : (selectedFoodType == 4) ? TFT_CYAN
                                                      : TFT_ORANGE;
        canvas.fillRect(cx + 34, cy - 12, 6, 6, crumbCol);
        canvas.fillRect(cx + 44, cy + 4, 6, 6, TFT_PINK);
    }
}

// 道具 / 健身器材互動動畫（1..4 動物專屬，5..8 Lifter 專屬）
inline void drawItemInteractionAnimation(int cx, int cy, int itemId, int frame)
{
    if (itemId == 1) // BELL
    {
        int swingX = (frame % 2 == 0) ? -6 : 6;
        int swingY = (frame % 2 == 0) ? -2 : 2;
        drawItemIcon8(cx + 48 + swingX, cy - 14 + swingY, 1, 3);
        canvas.fillRect(cx + 58, cy - 28 - (frame * 2), 5, 5, TFT_YELLOW);
    }
    else if (itemId == 2) // BALL
    {
        int ballX = cx + 48 - (frame % 3) * 4;
        int ballY = cy + 16 - ((frame % 2 == 0) ? 14 : 0);
        drawItemIcon8(ballX, ballY, 2, 3);
    }
    else if (itemId == 3) // TEASER
    {
        int waveX = (frame % 2 == 0) ? -8 : 8;
        int waveY = -20 - ((frame % 2) * 6);
        drawItemIcon8(cx + 44 + waveX, cy + waveY, 3, 3);
        drawPixelHeart8(cx - 46, cy - 34 - (frame * 3), 2, TFT_PINK, TFT_WHITE);
    }
    else if (itemId == 4) // WHEEL
    {
        int beltY = cy + 36;
        canvas.fillRoundRect(cx - 46, beltY, 92, 8, 3, canvas.color565(90, 100, 120));
        int offset = (frame * 14) % 66;
        canvas.fillRect(cx - 38 + offset, beltY + 3, 10, 2, TFT_CYAN);
        drawItemIcon8(cx + 50, cy - 8 + ((frame % 2 == 0) ? -4 : 4), 4, 3);
    }
    else if (itemId == 5) // DUMBELL
    {
        int liftY = (frame % 2 == 0) ? -26 : -6;
        drawItemIcon8(cx, cy + liftY, 5, 3);
    }
    else if (itemId == 6) // KETTLE
    {
        int swingX = (frame % 2 == 0) ? -16 : 16;
        int swingY = (frame % 2 == 0) ? -16 : 4;
        drawItemIcon8(cx + swingX, cy + swingY, 6, 3);
    }
    else if (itemId == 7) // BARBELL
    {
        int pressY = (frame % 2 == 0) ? -32 : -12;
        drawItemIcon8(cx, cy + pressY, 7, 3);
        canvas.fillRect(cx - 52, cy + pressY, 5, 5, TFT_RED);
        canvas.fillRect(cx + 47, cy + pressY, 5, 5, TFT_RED);
    }
    else if (itemId == 8) // TREADMILL
    {
        int beltY = cy + 36;
        canvas.fillRoundRect(cx - 46, beltY, 92, 8, 3, canvas.color565(90, 100, 120));
        int offset = (frame * 14) % 66;
        canvas.fillRect(cx - 38 + offset, beltY + 3, 10, 2, TFT_CYAN);
    }
}

// 依型態與表情繪製臉部表情細節（覆蓋在 16x16 公仔臉部區域）
inline void drawStageExpressionOverlay(int cx, int cy, int type, int stage,
                                       FaceExpression expr, float scale, int frame)
{
    // 貓貓在常態下直接保留 CAT_PIXEL_16 內建的藍眼與粉紅鼻/腮紅
    if (type == 0 && expr == EXPR_NORMAL)
    {
        return;
    }

    int sInt = max(1, (int)lroundf(scale));
    int topY = cy - (int)lroundf((16.0f * scale) / 2.0f);
    int leftEyeX = cx - (int)lroundf(3.0f * scale);
    int rightEyeX = cx + (int)lroundf(3.0f * scale);
    int eyeY = topY + (int)lroundf(5.0f * scale);
    int mouthY = topY + (int)lroundf(9.0f * scale);

    // 遮罩原本 16x16 的眼睛與嘴巴區塊（白貓維持純白底）
    uint16_t faceBg = (type == 0) ? TFT_WHITE : getStageVisualStyle(type, stage).mainCol;
    canvas.fillRect(leftEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 2, faceBg);
    canvas.fillRect(rightEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 2, faceBg);
    canvas.fillRect(cx - sInt * 2, mouthY - max(1, sInt / 2), sInt * 4, sInt * 2, faceBg);

    if (expr == EXPR_HAPPY)
    {
        // 笑眼弧線（^ ^）
        canvas.fillRect(leftEyeX - max(1, sInt / 2), eyeY - max(1, sInt / 2), sInt, max(1, sInt / 2 + 1), TFT_BLACK);
        canvas.fillRect(rightEyeX - max(1, sInt / 2), eyeY - max(1, sInt / 2), sInt, max(1, sInt / 2 + 1), TFT_BLACK);
        // 腮紅
        canvas.fillRect(leftEyeX - sInt, eyeY + sInt, sInt, max(1, sInt / 2 + 1), canvas.color565(255, 130, 150));
        canvas.fillRect(rightEyeX, eyeY + sInt, sInt, max(1, sInt / 2 + 1), canvas.color565(255, 130, 150));
        // 開口笑
        canvas.fillRoundRect(cx - sInt, mouthY, sInt * 2, sInt, 2, TFT_BLACK);
    }
    else if (expr == EXPR_HUNGRY)
    {
        // 肚子餓：圓睜大眼 + 波浪嘴
        canvas.fillCircle(leftEyeX, eyeY, max(2, sInt / 2 + 1), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, sInt / 2 + 1), TFT_BLACK);
        int wave = (frame % 2 == 0) ? -1 : 1;
        canvas.drawLine(cx - sInt, mouthY, cx, mouthY + wave, TFT_BLACK);
        canvas.drawLine(cx, mouthY + wave, cx + sInt, mouthY - wave, TFT_BLACK);
    }
    else if (expr == EXPR_TIRED)
    {
        // 老年/疲憊：安穩半閉眼
        canvas.fillRect(leftEyeX - max(1, sInt / 2), eyeY, sInt, max(2, sInt / 2), TFT_BLACK);
        canvas.fillRect(rightEyeX - max(1, sInt / 2), eyeY, sInt, max(2, sInt / 2), TFT_BLACK);
        canvas.drawLine(cx - max(1, sInt / 2), mouthY + max(1, sInt / 2),
                        cx + max(1, sInt / 2), mouthY + max(1, sInt / 2), TFT_BLACK);
    }
    else if (expr == EXPR_SAD_TEARS)
    {
        // 擴大遮罩下方眼淚軌跡區域
        canvas.fillRect(leftEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 3, faceBg);
        canvas.fillRect(rightEyeX - sInt, eyeY - sInt, sInt * 2, sInt * 3, faceBg);

        // 委屈眉與下垂眼
        canvas.drawLine(leftEyeX - max(1, sInt / 2), eyeY - sInt,
                        leftEyeX + max(1, sInt / 2), eyeY - max(1, sInt / 2), TFT_BLACK);
        canvas.drawLine(rightEyeX - max(1, sInt / 2), eyeY - max(1, sInt / 2),
                        rightEyeX + max(1, sInt / 2), eyeY - sInt, TFT_BLACK);

        canvas.fillCircle(leftEyeX, eyeY, max(2, sInt / 2), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, sInt / 2), TFT_BLACK);

        // 眼淚隨 frame 往下滴落
        int tearDrop = (frame % 2 == 0) ? 0 : max(2, sInt / 2 + 1);
        uint16_t tearCol = TFT_CYAN;
        canvas.fillRect(leftEyeX - max(1, sInt / 2), eyeY + max(2, sInt / 2) + tearDrop,
                        max(2, sInt / 2 + 1), max(3, sInt), tearCol);
        canvas.fillRect(rightEyeX, eyeY + max(2, sInt / 2) + tearDrop,
                        max(2, sInt / 2 + 1), max(3, sInt), tearCol);

        // 傷心下垂嘴
        canvas.drawLine(cx - max(1, sInt / 2), mouthY + max(1, sInt / 2), cx, mouthY, TFT_BLACK);
        canvas.drawLine(cx, mouthY, cx + max(1, sInt / 2), mouthY + max(1, sInt / 2), TFT_BLACK);
    }
    else
    {
        int s = constrain(stage, 0, MAX_STAGE);
        if (type == 2)
        {
            int browTilt = (s >= 3) ? -2 : 0;
            canvas.drawLine(leftEyeX - max(1, sInt / 2), eyeY - sInt + browTilt,
                            leftEyeX + max(1, sInt / 2), eyeY - sInt, TFT_BLACK);
            canvas.drawLine(rightEyeX - max(1, sInt / 2), eyeY - sInt,
                            rightEyeX + max(1, sInt / 2), eyeY - sInt + browTilt, TFT_BLACK);
        }
        else if (s == 0)
        {
            canvas.fillCircle(leftEyeX, eyeY, max(2, sInt / 2 + 1), TFT_BLACK);
            canvas.fillCircle(rightEyeX, eyeY, max(2, sInt / 2 + 1), TFT_BLACK);
            canvas.drawPixel(leftEyeX - 1, eyeY - 1, TFT_WHITE);
            canvas.drawPixel(rightEyeX - 1, eyeY - 1, TFT_WHITE);
        }
        canvas.fillCircle(leftEyeX, eyeY, max(2, sInt / 2), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, sInt / 2), TFT_BLACK);
        canvas.drawLine(cx - max(1, sInt / 2), mouthY + max(1, sInt / 2),
                        cx + max(1, sInt / 2), mouthY + max(1, sInt / 2), TFT_BLACK);
    }
}

inline void drawPetCharacter(int cx, int cy, int type, const String &state, int frame, float extraScale = 1.0f)
{
    int stage = getPetStage();
    StageVisualStyle style = getStageVisualStyle(type, stage);
    FaceExpression expr = resolveFaceExpression(state, myPet.hunger, myPet.happiness, stage);

    int bounce = (frame % 2 == 0) ? 0 : -4;
    if (stage == MAX_STAGE && type != 2)
    {
        bounce = (frame % 2 == 0) ? 0 : -1;
    }
    if (state == "PLAY")
    {
        if (activePlayItem == 3)
        {
            bounce = (frame % 2 == 0) ? -6 : 2;
        }
        else if (activePlayItem == 4 || activePlayItem == 8)
        {
            bounce = (frame % 2 == 0) ? -5 : 1;
        }
        else
        {
            bounce = (frame % 2 == 0) ? -10 : 3;
        }
    }
    if (state == "EAT")
        bounce = (frame % 2 == 0) ? -3 : 2;
    cy += bounce;

    float scaled = style.scale * extraScale;
    int drawScale = max(1, (int)lroundf(scaled));

    if (type == 1)
    {
        drawPixelPet16(cx, cy, DOG_PIXEL_16, drawScale, style.mainCol, style.accentCol, style.eyeHiCol);
    }
    else if (type == 2)
    {
        drawPixelPet16(cx, cy, LIFTER_PIXEL_16, drawScale, style.mainCol, style.accentCol, style.eyeHiCol);
    }
    else
    {
        drawPixelPet16(cx, cy, CAT_PIXEL_16, drawScale, style.mainCol, style.accentCol, style.eyeHiCol);
    }

    drawStageExpressionOverlay(cx, cy, type, stage, expr, scaled, frame);

    if (state == "PLAY" && activePlayItem > 0)
    {
        drawItemInteractionAnimation(cx, cy, activePlayItem, frame);
    }

    if (state == "EAT")
    {
        drawEatingFoodAnimation(cx, cy, frame);
    }

    if (state == "PET")
    {
        int heartSpreadX = (int)lroundf(44.0f * extraScale);
        drawPixelHeart8(cx - heartSpreadX, cy - 42 - (frame * 3), 2, TFT_RED, TFT_PINK);
        drawPixelHeart8(cx + heartSpreadX, cy - 38 - (frame * 3), 2, TFT_PINK, TFT_WHITE);
        drawPixelHeart8(cx, cy - 60 - (frame * 2), 2, TFT_RED, TFT_YELLOW);
    }
}