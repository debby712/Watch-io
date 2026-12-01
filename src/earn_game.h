#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <stdlib.h>
#include "ui_cards.h"
#include "evolution.h"

extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern int animFrame;
extern const uint16_t bgMenu240x280[];

extern bool hasItemInBag(int itemId);
extern void savePet();

static bool earnGameActive = false;
static bool earnFinished = false;
static unsigned long earnEndTime = 0;
static unsigned long lastEarnTickMs = 0;
static int earnScore = 0;
static int earnCombo = 0;
static int earnMaxCombo = 0;
static int earnCoinsEarned = 0;

// Lifter 節奏游標（0.0 ~ 1.0，中央 0.36 ~ 0.64 為命中區）
static float earnCursorPos = 0.0f;
static int earnCursorDir = 1;

// Cat / Dog 抓球目標座標與逾時時間
static int earnBallX = 120;
static int earnBallY = 120;
static unsigned long earnBallExpireMs = 0;

inline void spawnEarnBall(unsigned long now)
{
    earnBallX = random(38, 202);
    earnBallY = random(64, 196);
    earnBallExpireMs = now + 1500;
}

inline void startEarnMiniGame(unsigned long now)
{
    earnGameActive = true;
    earnFinished = false;
    earnEndTime = now + 10000; // 10 秒挑戰
    lastEarnTickMs = now;
    earnScore = 0;
    earnCombo = 0;
    earnMaxCombo = 0;
    earnCoinsEarned = 0;
    earnCursorPos = 0.0f;
    earnCursorDir = 1;
    if (myPet.type != 2)
    {
        spawnEarnBall(now);
    }
}

inline void finishEarnMiniGame()
{
    if (!earnGameActive)
        return;
    earnGameActive = false;
    earnFinished = true;

    int stageBonus = myPet.stage * 5;
    int baseGain = earnScore * (12 + stageBonus) + (earnMaxCombo / 3) * 10;

    if (myPet.type != 2 && (hasItemInBag(2) || hasItemInBag(1)))
    {
        baseGain += 15;
    }
    else if (myPet.type == 2 && (hasItemInBag(3) || hasItemInBag(4)))
    {
        baseGain += 15;
    }

    earnCoinsEarned = max(10, baseGain);
    myPet.coins += earnCoinsEarned;

    if (myPet.type == 2 && earnScore > 0)
    {
        myPet.hunger = max(0, myPet.hunger - min(6, earnScore / 3));
    }
    myPet.happiness = min(100, myPet.happiness + min(10, earnScore));
    savePet();
}

inline void updateEarnMiniGame(unsigned long now)
{
    if (!earnGameActive)
        return;

    if (now >= earnEndTime)
    {
        finishEarnMiniGame();
        return;
    }

    uint32_t dt = (lastEarnTickMs == 0) ? 20 : (now - lastEarnTickMs);
    lastEarnTickMs = now;

    if (myPet.type == 2)
    {
        float speed = (0.0014f + min(0.0012f, earnCombo * 0.00012f)) * (float)dt;
        earnCursorPos += earnCursorDir * speed;
        if (earnCursorPos >= 1.0f)
        {
            earnCursorPos = 1.0f;
            earnCursorDir = -1;
        }
        else if (earnCursorPos <= 0.0f)
        {
            earnCursorPos = 0.0f;
            earnCursorDir = 1;
        }
    }
    else
    {
        if (now >= earnBallExpireMs)
        {
            earnCombo = 0;
            spawnEarnBall(now);
        }
    }
}

// 回傳 true 代表已處理觸控事件（例如按了 BACK 要求回到 STATE_ACTIONS）
inline bool handleEarnMiniGameTouch(uint16_t tx, uint16_t ty, bool &backToActions)
{
    backToActions = false;

    // 底部 BACK 按鈕（留外圍 Padding）
    if (ty >= 228 && ty <= 264 && tx >= 60 && tx <= 180)
    {
        earnGameActive = false;
        earnFinished = false;
        backToActions = true;
        return true;
    }

    if (earnGameActive)
    {
        if (myPet.type == 2)
        {
            if (earnCursorPos >= 0.34f && earnCursorPos <= 0.66f)
            {
                earnScore++;
                earnCombo++;
                if (earnCombo > earnMaxCombo)
                    earnMaxCombo = earnCombo;
            }
            else
            {
                earnCombo = 0;
            }
            return true;
        }
        else
        {
            int dx = (int)tx - earnBallX;
            int dy = (int)ty - earnBallY;
            if (dx * dx + dy * dy <= 28 * 28)
            {
                earnScore++;
                earnCombo++;
                if (earnCombo > earnMaxCombo)
                    earnMaxCombo = earnCombo;
                spawnEarnBall(millis());
            }
            return true;
        }
    }

    if (earnFinished && ty >= 73 && ty <= 194 && tx >= 22 && tx <= 218)
    {
        startEarnMiniGame(millis());
        return true;
    }

    return false;
}

inline void renderEarnMiniGamePage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    unsigned long now = millis();
    int secLeft = earnGameActive ? max(0, (int)((earnEndTime - now + 999) / 1000)) : 0;

    // 頂部狀態卡（白底圓邊＋藍色 Shadow＋黑字）
    canvas.fillRoundRect(18, 17, 204, 30, 10, tft.color565(34, 76, 146));
    canvas.fillRoundRect(18, 14, 204, 30, 10, tft.color565(248, 250, 252));
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(28, 25);
    if (myPet.type == 2)
    {
        canvas.printf("REP RUSH   %ds   PTS:%d", secLeft, earnScore);
    }
    else
    {
        canvas.printf("CATCH BALL %ds   PTS:%d", secLeft, earnScore);
    }

    if (earnGameActive)
    {
        if (myPet.type == 2)
        {
            int barX = 24, barY = 116, barW = 192, barH = 26;
            canvas.fillRoundRect(barX, barY + 3, barW, barH, 10, tft.color565(34, 76, 146));
            canvas.fillRoundRect(barX, barY, barW, barH, 10, tft.color565(248, 250, 252));

            int hitX = barX + (int)(barW * 0.36f);
            int hitW = (int)(barW * 0.28f);
            canvas.fillRect(hitX, barY + 4, hitW, barH - 8, tft.color565(130, 220, 165));

            int curX = barX + (int)(earnCursorPos * (barW - 10));
            canvas.fillRoundRect(curX, barY - 4, 10, barH + 8, 4, TFT_RED);

            canvas.fillRoundRect(24, 165, 192, 34, 10, tft.color565(34, 76, 146));
            canvas.fillRoundRect(24, 162, 192, 34, 10, tft.color565(248, 250, 252));
            canvas.setTextSize(1);
            canvas.setTextColor(TFT_BLACK);
            canvas.setCursor(38, 175);
            canvas.printf("TAP IN GREEN ZONE!  x%d", max(1, earnCombo));
        }
        else
        {
            canvas.fillCircle(earnBallX, earnBallY + 3, 18, tft.color565(34, 76, 146));
            canvas.fillCircle(earnBallX, earnBallY, 18, tft.color565(248, 250, 252));
            canvas.drawCircle(earnBallX, earnBallY, 18, tft.color565(34, 76, 146));
            canvas.fillCircle(earnBallX, earnBallY, 10, tft.color565(235, 110, 45));

            canvas.setTextSize(1);
            canvas.setTextColor(TFT_WHITE);
            canvas.setCursor(66, 206);
            canvas.printf("COMBO: x%d", max(1, earnCombo));
        }
    }
    else if (earnFinished)
    {
        canvas.fillRoundRect(22, 76, 196, 118, 14, tft.color565(34, 76, 146));
        canvas.fillRoundRect(22, 73, 196, 118, 14, tft.color565(248, 250, 252));
        canvas.setTextSize(2);
        canvas.setTextColor(TFT_BLACK);
        canvas.setCursor(44, 92);
        canvas.printf("+$%d", earnCoinsEarned);

        canvas.setTextSize(1);
        canvas.setCursor(44, 126);
        canvas.printf("SCORE: %d   MAX COMBO: x%d", earnScore, max(1, earnMaxCombo));
        canvas.setCursor(44, 148);
        canvas.printf("WALLET: $%d", myPet.coins);
        canvas.setCursor(44, 168);
        canvas.print("TAP CARD TO PLAY AGAIN");
    }

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}