#pragma once
#include <Arduino.h>
#include "sprites.h"
#include "evolution.h"

extern int selectedFoodType;
extern int activePlayItem;
extern PetData myPet;

inline void drawEatingFoodAnimation(int cx, int cy, int frame)
{
    int step = frame % 4;
    int foodX = cx + 40 - (step * 5);
    int foodY = cy + 6 + ((step % 2 == 0) ? -4 : 4);

    if (step < 3)
    {
        drawFoodIcon8(foodX, foodY, selectedFoodType, 3);
    }
    else
    {
        canvas.fillRect(cx + 28, cy - 10, 6, 6, TFT_YELLOW);
        canvas.fillRect(cx + 38, cy + 4, 6, 6, TFT_ORANGE);
    }
}

inline void drawItemInteractionAnimation(int cx, int cy, int itemId, int frame)
{
    if (itemId == 1)
    {
        int swingX = (frame % 2 == 0) ? -6 : 6;
        int swingY = (frame % 2 == 0) ? -2 : 2;
        drawItemIcon8(cx + 42 + swingX, cy - 10 + swingY, 1, 3);
        canvas.fillRect(cx + 52, cy - 24 - (frame * 2), 5, 5, TFT_YELLOW);
    }
    else if (itemId == 2)
    {
        int ballX = cx + 42 - (frame % 3) * 4;
        int ballY = cy + 16 - ((frame % 2 == 0) ? 14 : 0);
        drawItemIcon8(ballX, ballY, 2, 3);
    }
    else if (itemId == 3)
    {
        int liftY = (frame % 2 == 0) ? -22 : -4;
        drawItemIcon8(cx, cy + liftY, 3, 3);
    }
    else if (itemId == 4)
    {
        int beltY = cy + 36;
        canvas.fillRoundRect(cx - 42, beltY, 84, 8, 3, canvas.color565(90, 100, 120));
        int offset = (frame * 12) % 60;
        canvas.fillRect(cx - 34 + offset, beltY + 3, 10, 2, TFT_CYAN);
    }
}

// 依型態與表情繪製臉部表情細節（覆蓋在 16x16 公仔臉部區域）
inline void drawStageExpressionOverlay(int cx, int cy, int type, int stage,
                                       FaceExpression expr, int scale, int frame)
{
    int topY = cy - (16 * scale) / 2;
    int leftEyeX = cx - 3 * scale;
    int rightEyeX = cx + 3 * scale;
    int eyeY = topY + 5 * scale;
    int mouthY = topY + 9 * scale;

    // 遮罩原本 16x16 的眼睛與嘴巴區塊
    uint16_t faceBg = getStageVisualStyle(type, stage).mainCol;
    canvas.fillRect(leftEyeX - scale, eyeY - scale, scale * 2, scale * 2, faceBg);
    canvas.fillRect(rightEyeX - scale, eyeY - scale, scale * 2, scale * 2, faceBg);
    canvas.fillRect(cx - scale * 2, mouthY - scale / 2, scale * 4, scale * 2, faceBg);

    if (expr == EXPR_HAPPY)
    {
        // 笑眼弧線（^ ^）
        canvas.fillRect(leftEyeX - scale / 2, eyeY - scale / 2, scale, scale / 2 + 1, TFT_BLACK);
        canvas.fillRect(rightEyeX - scale / 2, eyeY - scale / 2, scale, scale / 2 + 1, TFT_BLACK);
        // 腮紅
        canvas.fillRect(leftEyeX - scale, eyeY + scale, scale, scale / 2 + 1, canvas.color565(255, 130, 150));
        canvas.fillRect(rightEyeX, eyeY + scale, scale, scale / 2 + 1, canvas.color565(255, 130, 150));
        // 開口笑
        canvas.fillRoundRect(cx - scale, mouthY, scale * 2, scale, 2, TFT_BLACK);
    }
    else if (expr == EXPR_HUNGRY)
    {
        // 肚子餓：圓睜大眼 + 波浪嘴
        canvas.fillCircle(leftEyeX, eyeY, max(2, scale / 2 + 1), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, scale / 2 + 1), TFT_BLACK);
        int wave = (frame % 2 == 0) ? -1 : 1;
        canvas.drawLine(cx - scale, mouthY, cx, mouthY + wave, TFT_BLACK);
        canvas.drawLine(cx, mouthY + wave, cx + scale, mouthY - wave, TFT_BLACK);
    }
    else if (expr == EXPR_TIRED)
    {
        // 老年/疲憊：安穩半閉眼
        canvas.fillRect(leftEyeX - scale / 2, eyeY, scale, max(2, scale / 2), TFT_BLACK);
        canvas.fillRect(rightEyeX - scale / 2, eyeY, scale, max(2, scale / 2), TFT_BLACK);
        canvas.drawLine(cx - scale / 2, mouthY + scale / 2, cx + scale / 2, mouthY + scale / 2, TFT_BLACK);
    }
    else
    {
        // 依型態微調常態眼神與嘴角
        int s = constrain(stage, 0, MAX_STAGE);
        if (type == 2)
        {
            // 人類：隨壯碩度加強眉線角度
            int browTilt = (s >= 3) ? -2 : 0;
            canvas.drawLine(leftEyeX - scale / 2, eyeY - scale + browTilt,
                            leftEyeX + scale / 2, eyeY - scale, TFT_BLACK);
            canvas.drawLine(rightEyeX - scale / 2, eyeY - scale,
                            rightEyeX + scale / 2, eyeY - scale + browTilt, TFT_BLACK);
        }
        else if (s == 0)
        {
            // BB：大眼亮點
            canvas.fillCircle(leftEyeX, eyeY, max(2, scale / 2 + 1), TFT_BLACK);
            canvas.fillCircle(rightEyeX, eyeY, max(2, scale / 2 + 1), TFT_BLACK);
            canvas.drawPixel(leftEyeX - 1, eyeY - 1, TFT_WHITE);
            canvas.drawPixel(rightEyeX - 1, eyeY - 1, TFT_WHITE);
        }
        canvas.fillCircle(leftEyeX, eyeY, max(2, scale / 2), TFT_BLACK);
        canvas.fillCircle(rightEyeX, eyeY, max(2, scale / 2), TFT_BLACK);
        canvas.drawLine(cx - scale / 2, mouthY + scale / 2, cx + scale / 2, mouthY + scale / 2, TFT_BLACK);
    }
}

inline void drawPetCharacter(int cx, int cy, int type, const String &state, int frame)
{
    int stage = getPetStage();
    StageVisualStyle style = getStageVisualStyle(type, stage);
    FaceExpression expr = resolveFaceExpression(state, myPet.hunger, myPet.happiness, stage);

    int bounce = (frame % 2 == 0) ? 0 : -4;
    if (stage == MAX_STAGE && type != 2)
    {
        // 老年型態：動作更安穩低幅
        bounce = (frame % 2 == 0) ? 0 : -1;
    }
    if (state == "PLAY")
    {
        if (activePlayItem == 3)
        {
            bounce = (frame % 2 == 0) ? -6 : 2;
        }
        else if (activePlayItem == 4)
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

    int scale = style.scale;

    if (type == 1)
    {
        drawPixelPet16(cx, cy, DOG_PIXEL_16, scale, style.mainCol, style.accentCol, style.eyeHiCol);
    }
    else if (type == 2)
    {
        drawPixelPet16(cx, cy, LIFTER_PIXEL_16, scale, style.mainCol, style.accentCol, style.eyeHiCol);
    }
    else
    {
        drawPixelPet16(cx, cy, CAT_PIXEL_16, scale, style.mainCol, style.accentCol, style.eyeHiCol);
    }

    drawStageExpressionOverlay(cx, cy, type, stage, expr, scale, frame);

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
        canvas.fillRect(cx - 36, cy - 36 - (frame * 3), 8, 8, TFT_RED);
        canvas.fillRect(cx + 28, cy - 32 - (frame * 3), 8, 8, TFT_RED);
    }
}