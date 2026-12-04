#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "sprites.h"
#include "bg_menu.h"
#include "evolution.h"

#ifndef TEST_ITEM_ID
#define TEST_ITEM_ID 10
#endif

#ifndef HAIR_TONIC_ITEM_ID
#define HAIR_TONIC_ITEM_ID 11
#endif

extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern int animFrame;
extern int lastBoughtSlotIdx;
extern unsigned long lastBoughtAnimMs;

// 記錄最近一次成功購買的種類與 ID（1: 永久道具, 2: 食物），避免永久道具隱藏後 Dialog 找不到對應圖示
static int lastBoughtKind = 0;
static int lastBoughtItemId = 0;

// 由 main.cpp 定義的可視列表區、捲動變數與共用函式
extern const int MENU_LIST_TOP;
extern const int MENU_LIST_BOTTOM;
extern const int MENU_LIST_H;
extern const int MENU_ITEM_H;
extern const int MENU_ITEM_GAP;
extern const int MENU_ITEM_STEP;
extern int menuScrollY;
extern int getMaxMenuScrollY(int itemCount);
extern void drawMenuScrollBar(int itemCount);

// 由 reset_anim.h 提供的逐行下降置中繪圖函式
extern void drawResetGreetingLineInCard(int lineIdx, int x, int y, int w, int h,
                                        uint16_t textColor, uint8_t textSize);

// 由 shake_protein.h 提供
extern bool consumeAndUseTestItem();

// 使用 STEROID 或 TEST 一次 -> 脫髮/光頭階段往後一級（0: 滿髮 -> 1: 脫髮 -> 2: 光頭）
inline void advanceHairLossOnBoostItem()
{
    myPet.hairStage = constrain(myPet.hairStage + 1, HAIR_STAGE_FULL, MAX_HAIR_STAGE);
}

// 使用藍色生髮水 TONIC（放入 FEED 使用）-> 回復一級（2: 光頭 -> 1: 脫髮 -> 0: 滿髮）
inline bool consumeAndUseHairTonic()
{
    if (myPet.hairTonicQty <= 0)
        return false;
    myPet.hairTonicQty--;
    myPet.hairStage = constrain(myPet.hairStage - 1, HAIR_STAGE_FULL, MAX_HAIR_STAGE);
    myPet.happiness = min(100, myPet.happiness + 15);
    return true;
}

extern int getFoodHungerGain(int foodId);
extern const char *getItemName(int itemId);
extern int getItemCost(int itemId);
extern bool hasItemInBag(int itemId);
extern const char *getFoodName(int foodId);
extern int getFoodCost(int foodId);

// 依角色回傳專屬 4 種道具 ID
inline void getRoleItemIds(int petType, int outIds[4])
{
    if (petType == 2)
    {
        outIds[0] = 5; // DUMBELL
        outIds[1] = 6; // KETTLE
        outIds[2] = 7; // BARBELL
        outIds[3] = 8; // TREADMILL
    }
    else
    {
        outIds[0] = 1; // BELL
        outIds[1] = 2; // BALL
        outIds[2] = 3; // TEASER
        outIds[3] = 4; // WHEEL
    }
}

// 依角色回傳專屬 4 種食物 ID
inline void getRoleFoodIds(int petType, int outIds[4])
{
    if (petType == 2)
    {
        outIds[0] = 4; // PROTEIN
        outIds[1] = 5; // STEAK
        outIds[2] = 6; // CHICKEN
        outIds[3] = 7; // BANANA
    }
    else
    {
        outIds[0] = 0; // CAN
        outIds[1] = 1; // TREATS
        outIds[2] = 2; // SALMON
        outIds[3] = 3; // MILK
    }
}

// Menu List 的 ItemCard（白底圓邊＋藍色 Shadow＋黑字，支援 greetingLineIdx 載入下降置中動畫）
inline void drawPillMenuCard(int x, int y, int w, int h,
                             const char *title, const char *subText = nullptr,
                             bool hasIcon = false, int iconKind = 0, int iconId = 0,
                             int greetingLineIdx = -1)
{
    int radius = h / 2;
    const int shadowDy = 3;

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t fillCol = tft.color565(248, 250, 252);
    uint16_t borderCol = tft.color565(135, 178, 220);
    uint16_t textBlack = TFT_BLACK;
    uint16_t subBlue = tft.color565(34, 76, 146);

    canvas.fillRoundRect(x, y + shadowDy, w, h, radius, shadowCol);
    canvas.fillRoundRect(x, y, w, h, radius, fillCol);
    canvas.drawRoundRect(x, y, w, h, radius, borderCol);

    if (greetingLineIdx >= 0)
    {
        drawResetGreetingLineInCard(greetingLineIdx, x, y, w, h, textBlack, 1);
        return;
    }

    canvas.setTextWrap(false);

    if (hasIcon)
    {
        int iconScale = 3;
        int iconPx = 8 * iconScale; // 24x24
        int iconX = x + 14;
        int iconY = y + (h - iconPx) / 2;
        if (iconKind == 1)
        {
            drawItemIcon8(iconX + iconPx / 2, iconY + iconPx / 2, iconId, iconScale);
        }
        else if (iconKind == 2)
        {
            drawFoodIcon8(iconX + iconPx / 2, iconY + iconPx / 2, iconId, iconScale);
        }
        else if (iconKind == 3)
        {
            drawSteroidIcon8(iconX + iconPx / 2, iconY + iconPx / 2, iconScale);
        }
        else if (iconKind == 4)
        {
            drawRedSteroidIcon8(iconX + iconPx / 2, iconY + iconPx / 2, iconScale);
        }
        else if (iconKind == 5)
        {
            drawBlueHairTonicIcon8(iconX + iconPx / 2, iconY + iconPx / 2, iconScale);
        }

        int textX = iconX + iconPx + 10;
        canvas.setTextColor(textBlack);
        canvas.setTextSize(2);
        canvas.setCursor(textX, y + (subText != nullptr ? 7 : (h - 16) / 2));
        canvas.print(title);

        if (subText != nullptr)
        {
            canvas.setTextColor(subBlue);
            canvas.setTextSize(1);
            canvas.setCursor(textX, y + 27);
            canvas.print(subText);
        }
    }
    else
    {
        int textW = (int)strlen(title) * 12;
        int textX = x + (w - textW) / 2;
        canvas.setTextColor(textBlack);
        canvas.setTextSize(2);
        canvas.setCursor(max(x + radius, textX), y + (h - 16) / 2);
        canvas.print(title);
    }

    canvas.setTextSize(1);
}

struct ShopCardEntry
{
    int kind; // 1: 永久道具, 2: 食物
    int id;   // itemId (1..9) 或 foodId (0..7)
    const char *name;
    int price;
    bool owned;
};

static const int SHOP_MAX_CARDS = 8;

// 商店清單：只放可購買的商品（自動 Hide 掉已擁有的永久道具）
inline int buildShopEntries(ShopCardEntry entries[SHOP_MAX_CARDS])
{
    int count = 0;

    int itemIds[4];
    int foodIds[4];
    getRoleItemIds(myPet.type, itemIds);
    getRoleFoodIds(myPet.type, foodIds);

    for (int i = 0; i < 4; i++)
    {
        int id = itemIds[i];
        if (!hasItemInBag(id))
        {
            entries[count++] = {1, id, getItemName(id), getItemCost(id), false};
        }
    }

    for (int i = 0; i < 4; i++)
    {
        int fid = foodIds[i];
        entries[count++] = {2, fid, getFoodName(fid), getFoodCost(fid), false};
    }

    return count;
}

static const int SHOP_CARD_X = 18;
static const int SHOP_CARD_W = 196;
static const int SHOP_CARD_H = 50;
static const int SHOP_CARD_GAP = 7;
static const int SHOP_CARD_STEP = SHOP_CARD_H + SHOP_CARD_GAP; // 57px
static const int SHOP_LIST_TOP = 46;
static const int SHOP_LIST_BOTTOM = 218;
static const int SHOP_LIST_H = SHOP_LIST_BOTTOM - SHOP_LIST_TOP; // 172px

inline int getShopMaxScrollY(int totalItems)
{
    if (totalItems <= 0)
        return 0;
    int totalH = totalItems * SHOP_CARD_STEP - SHOP_CARD_GAP;
    return max(0, totalH - SHOP_LIST_H);
}

inline int getShopTotalCardCount()
{
    ShopCardEntry tmp[SHOP_MAX_CARDS];
    return buildShopEntries(tmp);
}

inline void drawShopFullWidthCard(int slotIdx, int x, int y, const ShopCardEntry &entry,
                                  bool playBoughtAnim, int frame)
{
    int bobY = playBoughtAnim ? ((frame % 2 == 0) ? -2 : 0) : 0;
    int cy = y + bobY;
    int radius = 14;
    const int shadowDy = 3;

    bool canAfford = (myPet.coins >= entry.price);

    uint16_t shadowCol = canAfford ? tft.color565(34, 76, 146) : tft.color565(92, 98, 108);
    uint16_t fillCol = canAfford ? tft.color565(248, 250, 252) : tft.color565(202, 206, 212);
    uint16_t borderCol = playBoughtAnim
                             ? tft.color565(25, 155, 75)
                             : (canAfford ? tft.color565(135, 178, 220) : tft.color565(138, 144, 154));
    uint16_t mainTextCol = canAfford ? TFT_BLACK : tft.color565(105, 110, 118);
    uint16_t subTextCol = canAfford ? tft.color565(34, 76, 146) : tft.color565(118, 124, 132);

    canvas.fillRoundRect(x, cy + shadowDy, SHOP_CARD_W, SHOP_CARD_H, radius, shadowCol);
    canvas.fillRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, radius, fillCol);
    canvas.drawRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, radius, borderCol);

    canvas.setClipRect(x + 4, cy + 2, SHOP_CARD_W - 8, SHOP_CARD_H - 2);
    canvas.setTextWrap(false);

    const int iconScale = 3;
    const int iconPx = 8 * iconScale;
    int iconX = x + 10;
    int iconY = cy + (SHOP_CARD_H - iconPx) / 2;
    if (entry.kind == 1)
    {
        drawItemIcon8(iconX + iconPx / 2, iconY + iconPx / 2, entry.id, iconScale);
    }
    else
    {
        drawFoodIcon8(iconX + iconPx / 2, iconY + iconPx / 2, entry.id, iconScale);
    }

    canvas.setTextSize(2);
    canvas.setTextColor(mainTextCol);
    canvas.setCursor(x + 40, cy + 9);
    canvas.print(entry.name);

    canvas.setTextSize(1);
    if (playBoughtAnim)
    {
        canvas.setTextColor(tft.color565(20, 130, 60));
        canvas.setCursor(x + 40, cy + 31);
        canvas.print("BOUGHT!");
    }
    else if (entry.kind == 2)
    {
        canvas.setTextColor(subTextCol);
        canvas.setCursor(x + 40, cy + 31);
        canvas.printf("FOOD  x%d", myPet.foodQty[entry.id]);
    }
    else
    {
        canvas.setTextColor(canAfford ? TFT_BLACK : subTextCol);
        canvas.setCursor(x + 40, cy + 31);
        canvas.print("ITEM");
    }

    char priceBuf[12];
    snprintf(priceBuf, sizeof(priceBuf), "$%d", entry.price);
    int priceW = (int)strlen(priceBuf) * 12;
    canvas.setTextSize(2);
    canvas.setTextColor(mainTextCol);
    canvas.setCursor(x + SHOP_CARD_W - priceW - 10, cy + (SHOP_CARD_H - 16) / 2);
    canvas.print(priceBuf);

    canvas.clearClipRect();
    canvas.setTextSize(1);
    (void)slotIdx;
}

// 讓 8x8 Pixel Art 在正方形 Card 內漸變淡入顯示
inline void drawFadingPixelIcon8(int kind, int id, int cx, int cy, int scale,
                                 uint16_t cardBgCol, float fadeT)
{
    fadeT = constrain(fadeT, 0.0f, 1.0f);
    if (fadeT <= 0.01f)
        return;

    const int pxSize = 8 * scale; // 48x48 (scale = 6)
    const int drawX = cx - pxSize / 2;
    const int drawY = cy - pxSize / 2 + (int)lroundf((1.0f - fadeT) * 6.0f);

    if (kind == 1)
        drawItemIcon8(drawX + pxSize / 2, drawY + pxSize / 2, id, scale);
    else if (kind == 2)
        drawFoodIcon8(drawX + pxSize / 2, drawY + pxSize / 2, id, scale);

    if (fadeT < 0.99f)
    {
        int step = (fadeT < 0.35f) ? 2 : 4;
        int keepMod = (fadeT < 0.35f) ? 1 : ((fadeT < 0.70f) ? 2 : 3);
        for (int py = drawY; py < drawY + pxSize; py += step)
        {
            for (int px = drawX; px < drawX + pxSize; px += step)
            {
                int hashVal = ((px * 7 + py * 13) & 3);
                if (hashVal >= keepMod)
                {
                    canvas.fillRect(px, py, step, step, cardBgCol);
                }
            }
        }
    }
}

// 購買成功後以 bgMenu240x280 為背景：上方 "Bought" 卡片 + 下方正方形 Card 包住漸變 Pixel Art
inline void drawBoughtDialog(int boughtKind, int boughtId, int frame)
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t fillCol = tft.color565(248, 250, 252);
    uint16_t borderCol = tft.color565(135, 178, 220);
    const int shadowDy = 3;

    const int titleCardX = 24;
    const int titleCardY = 34;
    const int titleCardW = 192;
    const int titleCardH = 48;
    const int titleRadius = 14;

    canvas.fillRoundRect(titleCardX, titleCardY + shadowDy, titleCardW, titleCardH, titleRadius, shadowCol);
    canvas.fillRoundRect(titleCardX, titleCardY, titleCardW, titleCardH, titleRadius, fillCol);
    canvas.drawRoundRect(titleCardX, titleCardY, titleCardW, titleCardH, titleRadius, borderCol);

    const char *title = "Bought";
    int titleW = (int)strlen(title) * 18;
    canvas.setTextWrap(false);
    canvas.setTextSize(3);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(titleCardX + (titleCardW - titleW) / 2, titleCardY + (titleCardH - 24) / 2);
    canvas.print(title);

    const int sqSize = 112;
    const int sqX = (240 - sqSize) / 2;
    const int sqY = 104;
    const int sqRadius = 14;

    canvas.fillRoundRect(sqX, sqY + shadowDy, sqSize, sqSize, sqRadius, shadowCol);
    canvas.fillRoundRect(sqX, sqY, sqSize, sqSize, sqRadius, fillCol);
    canvas.drawRoundRect(sqX, sqY, sqSize, sqSize, sqRadius, borderCol);

    unsigned long elapsed = millis() - lastBoughtAnimMs;
    float fadeT = (float)elapsed / 500.0f;
    if (fadeT > 1.0f)
        fadeT = 1.0f;

    int bobY = (fadeT >= 1.0f && (frame % 2 == 0)) ? -2 : 0;
    const int iconScale = 6;
    int iconCx = sqX + sqSize / 2;
    int iconCy = sqY + sqSize / 2 + bobY;

    canvas.setClipRect(sqX + 4, sqY + 4, sqSize - 8, sqSize - 8);
    drawFadingPixelIcon8(boughtKind, boughtId, iconCx, iconCy, iconScale, fillCol, fadeT);
    canvas.clearClipRect();

    canvas.setTextSize(1);
}

inline void drawShopScrollBar(int totalItems)
{
    int maxScroll = getShopMaxScrollY(totalItems);
    if (maxScroll <= 0)
        return;

    int trackX = 220;
    int trackY = SHOP_LIST_TOP + 2;
    int trackH = SHOP_LIST_H - 4;
    int thumbH = max(20, (trackH * SHOP_LIST_H) / (maxScroll + SHOP_LIST_H));
    int thumbY = trackY + ((trackH - thumbH) * menuScrollY) / maxScroll;

    canvas.fillRoundRect(trackX, trackY, 4, trackH, 2, tft.color565(28, 36, 50));
    canvas.fillRoundRect(trackX, thumbY, 4, thumbH, 2, TFT_CYAN);
}

inline void renderItemSelectPage()
{
    unsigned long now = millis();
    bool animActive = (lastBoughtSlotIdx >= 0 && (now - lastBoughtAnimMs < 1300));
    if (!animActive && lastBoughtSlotIdx >= 0)
    {
        lastBoughtSlotIdx = -1;
        lastBoughtKind = 0;
        lastBoughtItemId = 0;
    }

    if (animActive && lastBoughtKind > 0)
    {
        drawBoughtDialog(lastBoughtKind, lastBoughtItemId, animFrame);
        return;
    }

    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    canvas.fillRoundRect(48, 17, 144, 24, 10, tft.color565(34, 76, 146));
    canvas.fillRoundRect(48, 14, 144, 24, 10, tft.color565(248, 250, 252));
    canvas.drawRoundRect(48, 14, 144, 24, 10, tft.color565(135, 178, 220));
    char coinBuf[16];
    snprintf(coinBuf, sizeof(coinBuf), "$%d", myPet.coins);
    int coinW = (int)strlen(coinBuf) * 12;
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(48 + (144 - coinW) / 2, 18);
    canvas.print(coinBuf);

    ShopCardEntry entries[SHOP_MAX_CARDS];
    int cardCount = buildShopEntries(entries);

    menuScrollY = constrain(menuScrollY, 0, getShopMaxScrollY(cardCount));

    canvas.setClipRect(16, SHOP_LIST_TOP, 204, SHOP_LIST_H + 3);
    for (int i = 0; i < cardCount; i++)
    {
        int cy = SHOP_LIST_TOP + i * SHOP_CARD_STEP - menuScrollY;
        if (cy + SHOP_CARD_H + 3 < SHOP_LIST_TOP || cy > SHOP_LIST_BOTTOM + 3)
            continue;

        drawShopFullWidthCard(i, SHOP_CARD_X, cy, entries[i], false, animFrame);
    }
    canvas.clearClipRect();

    drawShopScrollBar(cardCount);

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}

// FEED 頁面：顯示現有食物 + 已擁有的 STEROID + 已擁有的紅色 TEST + 已擁有的藍色生髮水 TONIC
inline void renderFeedSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    bool hasSteroid = (myPet.steroidQty > 0);
    bool hasTest = (myPet.testQty > 0);
    bool hasTonic = (myPet.hairTonicQty > 0);

    int foodIds[4];
    getRoleFoodIds(myPet.type, foodIds);

    int validFoods[4];
    int validCount = 0;
    for (int i = 0; i < 4; i++)
    {
        if (myPet.foodQty[foodIds[i]] > 0)
        {
            validFoods[validCount++] = foodIds[i];
        }
    }

    int totalListCount = (hasSteroid ? 1 : 0) + (hasTest ? 1 : 0) + (hasTonic ? 1 : 0) + validCount;

    if (totalListCount == 0)
    {
        canvas.fillRoundRect(18, 96, 204, 44, 12, tft.color565(34, 76, 146));
        canvas.fillRoundRect(18, 93, 204, 44, 12, tft.color565(248, 250, 252));
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_BLACK);
        canvas.setCursor(36, 110);
        canvas.print("NO FOOD IN BAG (BUY IN ITEM)");
    }
    else
    {
        menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(totalListCount));
        canvas.setClipRect(16, MENU_LIST_TOP, 204, MENU_LIST_H + 3);

        int rowIdx = 0;
        if (hasSteroid)
        {
            int iy = MENU_LIST_TOP + rowIdx * MENU_ITEM_STEP - menuScrollY;
            rowIdx++;
            if (iy + MENU_ITEM_H + 3 >= MENU_LIST_TOP && iy <= MENU_LIST_BOTTOM + 3)
            {
                char subBuf[24];
                snprintf(subBuf, sizeof(subBuf), "QTY x%d  HAIR -1LV", myPet.steroidQty);
                drawPillMenuCard(18, iy, 196, MENU_ITEM_H, "STEROID", subBuf, true, 3, STEROID_ITEM_ID);
            }
        }

        if (hasTest)
        {
            int iy = MENU_LIST_TOP + rowIdx * MENU_ITEM_STEP - menuScrollY;
            rowIdx++;
            if (iy + MENU_ITEM_H + 3 >= MENU_LIST_TOP && iy <= MENU_LIST_BOTTOM + 3)
            {
                char subBuf[24];
                snprintf(subBuf, sizeof(subBuf), "QTY x%d  HAIR -1LV", myPet.testQty);
                drawPillMenuCard(18, iy, 196, MENU_ITEM_H, "TEST", subBuf, true, 4, TEST_ITEM_ID);
            }
        }

        if (hasTonic)
        {
            int iy = MENU_LIST_TOP + rowIdx * MENU_ITEM_STEP - menuScrollY;
            rowIdx++;
            if (iy + MENU_ITEM_H + 3 >= MENU_LIST_TOP && iy <= MENU_LIST_BOTTOM + 3)
            {
                char subBuf[24];
                snprintf(subBuf, sizeof(subBuf), "QTY x%d  HAIR +1LV", myPet.hairTonicQty);
                drawPillMenuCard(18, iy, 196, MENU_ITEM_H, "TONIC", subBuf, true, 5, HAIR_TONIC_ITEM_ID);
            }
        }

        for (int i = 0; i < validCount; i++)
        {
            int fid = validFoods[i];
            int iy = MENU_LIST_TOP + rowIdx * MENU_ITEM_STEP - menuScrollY;
            rowIdx++;
            if (iy + MENU_ITEM_H + 3 < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM + 3)
                continue;

            char subBuf[24];
            snprintf(subBuf, sizeof(subBuf), "QTY x%d  +%d HUN", myPet.foodQty[fid], getFoodHungerGain(fid));
            drawPillMenuCard(18, iy, 196, MENU_ITEM_H, getFoodName(fid), subBuf, true, 2, fid);
        }
        canvas.clearClipRect();
        drawMenuScrollBar(totalListCount);
    }

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}

inline void renderPlayItemSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    int bagIds[MAX_BAG_ITEMS];
    int bagCount = 0;
    for (int i = 0; i < MAX_BAG_ITEMS; i++)
    {
        if (myPet.bagItems[i] > 0 && myPet.bagItems[i] != STEROID_ITEM_ID && myPet.bagItems[i] != HAIR_TONIC_ITEM_ID)
        {
            bagIds[bagCount++] = myPet.bagItems[i];
        }
    }
    int totalItems = bagCount + 1;
    menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(totalItems));

    canvas.setClipRect(16, MENU_LIST_TOP, 204, MENU_LIST_H + 3);
    for (int i = 0; i < totalItems; i++)
    {
        int iy = MENU_LIST_TOP + i * MENU_ITEM_STEP - menuScrollY;
        if (iy + MENU_ITEM_H + 3 < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM + 3)
            continue;

        if (i < bagCount)
        {
            int id = bagIds[i];
            drawPillMenuCard(18, iy, 196, MENU_ITEM_H, getItemName(id), nullptr, true, 1, id);
        }
        else
        {
            drawPillMenuCard(18, iy, 196, MENU_ITEM_H, (myPet.type == 2) ? "WORKOUT" : "PLAY");
        }
    }
    canvas.clearClipRect();
    drawMenuScrollBar(totalItems);

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}