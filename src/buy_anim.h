#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "bg_menu.h"
#include "sprites.h"

extern LGFX_Sprite canvas;

// kind: 1 = 永久道具 (id: 1..8), 2 = 食物 (id: 0..7)
static bool buyAnimActive = false;
static unsigned long buyAnimStartMs = 0;
static const unsigned long BUY_ANIM_DURATION_MS = 1400;
static int buyAnimKind = 0;
static int buyAnimId = 0;

inline void startBuyItemAnim(int kind, int id, unsigned long nowMs)
{
    buyAnimKind = kind;
    buyAnimId = id;
    buyAnimStartMs = nowMs;
    buyAnimActive = true;
}

inline bool isBuyItemAnimActive(unsigned long nowMs)
{
    if (!buyAnimActive)
        return false;

    // 處理 millis() 回繞或逾時自動結束，避免卡住
    if (nowMs < buyAnimStartMs || (nowMs - buyAnimStartMs) >= BUY_ANIM_DURATION_MS)
    {
        buyAnimActive = false;
        return false;
    }
    return true;
}

inline void renderBuyItemAnimOverlay(unsigned long nowMs)
{
    if (!isBuyItemAnimActive(nowMs))
        return;

    // 鋪上 bgMenu240x280 背景
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    unsigned long elapsed = nowMs - buyAnimStartMs;
    int bob = ((elapsed / 180) % 2 == 0) ? -2 : 2;

    const int boxW = 136;
    const int boxH = 136;
    const int boxX = (240 - boxW) / 2;
    const int boxY = (280 - boxH) / 2 + bob;

    uint16_t shadowCol = canvas.color565(22, 34, 58);
    uint16_t fillCol = canvas.color565(248, 250, 252);
    uint16_t borderCol = canvas.color565(34, 76, 146);
    uint16_t accentCol = canvas.color565(45, 195, 155);

    canvas.fillRoundRect(boxX + 3, boxY + 4, boxW, boxH, 14, shadowCol);
    canvas.fillRoundRect(boxX, boxY, boxW, boxH, 14, fillCol);
    canvas.drawRoundRect(boxX, boxY, boxW, boxH, 14, borderCol);
    canvas.drawRoundRect(boxX + 4, boxY + 4, boxW - 8, boxH - 8, 11, accentCol);

    canvas.setTextSize(2);
    canvas.setTextColor(borderCol);
    canvas.setCursor(boxX + 26, boxY + 20);
    canvas.print("BOUGHT");

    int iconCx = 120;
    int iconCy = boxY + 86;
    if (buyAnimKind == 1)
    {
        drawBaseItem32(iconCx, iconCy, buyAnimId, 5);
    }
    else if (buyAnimKind == 2)
    {
        drawBaseFood32(iconCx, iconCy, buyAnimId, 5);
    }
}