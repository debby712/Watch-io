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

// 記錄最近一次成功購買的種類與 ID（1: 永久道具, 2: 食物）
static int lastBoughtKind = 0;
static int lastBoughtItemId = 0;

// ==========================================
// 2-Column 1x1 Grid 版面常數與座標計算（240x280）
// ==========================================
static const int GRID_COLS = 2;
static const int GRID_MARGIN_X = 10;
static const int GRID_GAP_X = 8;
static const int GRID_GAP_Y = 8;
static const int GRID_CARD_W = (240 - GRID_MARGIN_X * 2 - GRID_GAP_X) / GRID_COLS; // 106px
static const int GRID_CARD_H = 106;                                                // 1:1 正方形卡片高度
static const int GRID_ROW_STEP = GRID_CARD_H + GRID_GAP_Y;                         // 114px
static const int GRID_LIST_TOP = 46;
static const int GRID_LIST_BOTTOM = 220;
static const int GRID_LIST_H = GRID_LIST_BOTTOM - GRID_LIST_TOP; // 174px

inline void getGridCardRect(int idx, int scrollY, int &outX, int &outY, int &outW, int &outH)
{
    int col = idx % GRID_COLS;
    int row = idx / GRID_COLS;
    outW = GRID_CARD_W;
    outH = GRID_CARD_H;
    outX = GRID_MARGIN_X + col * (GRID_CARD_W + GRID_GAP_X);
    outY = GRID_LIST_TOP + row * GRID_ROW_STEP - scrollY;
}

inline int getCardGridMaxScrollY(int totalCards)
{
    if (totalCards <= 0)
        return 0;
    int totalRows = (totalCards + GRID_COLS - 1) / GRID_COLS;
    int contentHeight = totalRows * GRID_ROW_STEP - GRID_GAP_Y;
    return max(0, contentHeight - GRID_LIST_H);
}

inline int hitTestCardGrid(int tx, int ty, int scrollY, int totalCards)
{
    if (ty < GRID_LIST_TOP || ty > GRID_LIST_BOTTOM)
        return -1;
    if (totalCards <= 0)
        return -1;

    int contentY = ty - GRID_LIST_TOP + scrollY;
    if (contentY < 0)
        return -1;

    int row = contentY / GRID_ROW_STEP;
    int inRowY = contentY % GRID_ROW_STEP;
    if (inRowY > GRID_CARD_H)
        return -1;

    int col = -1;
    int col0X = GRID_MARGIN_X;
    int col1X = GRID_MARGIN_X + GRID_CARD_W + GRID_GAP_X;
    if (tx >= col0X && tx <= col0X + GRID_CARD_W)
        col = 0;
    else if (tx >= col1X && tx <= col1X + GRID_CARD_W)
        col = 1;
    else
        return -1;

    int idx = row * GRID_COLS + col;
    if (idx < 0 || idx >= totalCards)
        return -1;
    return idx;
}

inline void drawGridScrollBar(int totalCards)
{
    int maxScroll = getCardGridMaxScrollY(totalCards);
    if (maxScroll <= 0)
        return;

    int trackX = 232;
    int trackY = GRID_LIST_TOP + 2;
    int trackH = GRID_LIST_H - 4;
    int thumbH = max(20, (trackH * GRID_LIST_H) / (maxScroll + GRID_LIST_H));
    int thumbY = trackY + ((trackH - thumbH) * menuScrollY) / maxScroll;

    canvas.fillRoundRect(trackX, trackY, 4, trackH, 2, tft.color565(28, 36, 50));
    canvas.fillRoundRect(trackX, thumbY, 4, thumbH, 2, TFT_CYAN);
}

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
extern const char *getWorkoutName(int workoutId);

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
            drawBaseItem32(iconX + iconPx / 2, iconY + iconPx / 2, iconId, iconScale);
        }
        else if (iconKind == 2)
        {
            drawBaseFood32(iconX + iconPx / 2, iconY + iconPx / 2, iconId, iconScale);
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
    int id;   // itemId (1..9) 或 foodId (0..FOOD_ITEM_COUNT-1)
    const char *name;
    int price;
    bool owned;
};

static const int SHOP_MAX_CARDS = WORKOUT_ITEM_COUNT + FOOD_ITEM_COUNT + 4;

// 商店清單：放入未擁有的全部 WORKOUT_ITEM_COUNT 種器材 + 全部 FOOD_ITEM_COUNT 種食物
inline int buildShopEntries(ShopCardEntry entries[SHOP_MAX_CARDS])
{
    int count = 0;

    for (int wid = 1; wid <= WORKOUT_ITEM_COUNT && count < SHOP_MAX_CARDS; ++wid)
    {
        bool owned = hasItemInBag(wid);
        Serial.printf("[SHOP] wid=%d owned=%d name=%s cost=%d count=%d\n",
                      wid, owned ? 1 : 0, getItemName(wid), getItemCost(wid), count);
        if (!owned)
        {
            entries[count++] = {1, wid, getItemName(wid), getItemCost(wid), false};
        }
    }

    for (int fid = 0; fid < FOOD_ITEM_COUNT && count < SHOP_MAX_CARDS; ++fid)
    {
        entries[count++] = {2, fid, getFoodName(fid), getFoodCost(fid), false};
    }

    return count;
}
inline int getShopMaxScrollY(int totalItems)
{
    return getCardGridMaxScrollY(totalItems);
}

inline int getShopTotalCardCount()
{
    ShopCardEntry tmp[SHOP_MAX_CARDS];
    return buildShopEntries(tmp);
}

// 1x1 正方形卡片繪製（2-Column Grid 共用：商店與背包餵食）
inline void drawSquareGridCard(int x, int y, int w, int h,
                               int iconKind, int iconId,
                               const char *title, const char *subText,
                               const char *topRightText, bool enabled,
                               bool playBoughtAnim, int frame)
{
    int bobY = playBoughtAnim ? ((frame % 2 == 0) ? -2 : 0) : 0;
    int cy = y + bobY;
    int radius = 12;
    const int shadowDy = 3;

    uint16_t shadowCol = enabled ? tft.color565(34, 76, 146) : tft.color565(92, 98, 108);
    uint16_t fillCol = enabled ? tft.color565(248, 250, 252) : tft.color565(202, 206, 212);
    uint16_t borderCol = playBoughtAnim
                             ? tft.color565(25, 155, 75)
                             : (enabled ? tft.color565(135, 178, 220) : tft.color565(138, 144, 154));
    uint16_t mainTextCol = enabled ? TFT_BLACK : tft.color565(105, 110, 118);
    uint16_t subTextCol = enabled ? tft.color565(34, 76, 146) : tft.color565(118, 124, 132);

    canvas.fillRoundRect(x, cy + shadowDy, w, h, radius, shadowCol);
    canvas.fillRoundRect(x, cy, w, h, radius, fillCol);
    canvas.drawRoundRect(x, cy, w, h, radius, borderCol);

    canvas.setClipRect(x + 3, cy + 2, w - 6, h - 2);
    canvas.setTextWrap(false);
    canvas.setTextSize(1);

    if (topRightText != nullptr && topRightText[0] != '\0')
    {
        int trW = (int)strlen(topRightText) * 6;
        canvas.setTextColor(subTextCol);
        canvas.setCursor(x + w - trW - 6, cy + 6);
        canvas.print(topRightText);
    }

    // 食物圖示縮小並置中（2x 縮放，落在卡片中央區域 cy + 40）
    int topReserve = 12;
    int bottomReserve = (subText != nullptr && subText[0] != '\0') ? 32 : 20;

    if (topRightText != nullptr && topRightText[0] != '\0')
    {
        int trW = (int)strlen(topRightText) * 6;
        canvas.setTextColor(subTextCol);
        canvas.setCursor(x + w - trW - 6, cy + 6);
        canvas.print(topRightText);
    }

    int iconScale = (iconKind < 3) ? 2 : 3;

    int iconAreaTop = cy + topReserve;
    int iconAreaBottom = cy + h - bottomReserve;
    int iconCx = x + w / 2;
    int iconCy = iconAreaTop + (iconAreaBottom - iconAreaTop) / 2;
    if (iconKind == 1)
    {
        drawWorkoutById32(iconCx, iconCy, iconId, iconScale);
    }
    else if (iconKind == 2)
    {
        drawFoodById32(iconCx, iconCy, iconId, iconScale);
    }
    else if (iconKind == 3)
    {
        drawSteroidIcon8(iconCx, iconCy, iconScale);
    }
    else if (iconKind == 4)
    {
        drawRedSteroidIcon8(iconCx, iconCy, iconScale);
    }
    else if (iconKind == 5)
    {
        drawBlueHairTonicIcon8(iconCx, iconCy, iconScale);
    }

    int titleW = (int)strlen(title) * 6;
    canvas.setTextColor(TFT_BLACK);
    canvas.setTextSize(1);
    canvas.setCursor(x + max(4, (w - titleW) / 2), cy + 74);
    canvas.print(title);

    int clipTop = max(cy + 2, GRID_LIST_TOP);
    int clipBot = min(cy + h + shadowDy, GRID_LIST_BOTTOM);
    if (clipBot <= clipTop)
    {
        return;
    }
    canvas.setClipRect(x + 2, clipTop, w - 4, clipBot - clipTop);

    canvas.clearClipRect();
}

// 讓 Pixel Art 在正方形 Card 內漸變淡入並置中顯示
inline void drawFadingPixelIcon8(int kind, int id, int cx, int cy, int scale,
                                 uint16_t cardBgCol, float fadeT)
{
    fadeT = constrain(fadeT, 0.0f, 1.0f);
    if (fadeT <= 0.01f)
        return;

    int safeScale = max(1, scale);
    const int pxSize = FOOD_32_W * safeScale;
    const int drawX = cx - pxSize / 2;
    const int drawY = cy - pxSize / 2 + (int)lroundf((1.0f - fadeT) * 6.0f);

    if (kind == 1)
        drawWorkoutById32(drawX + pxSize / 2, drawY + pxSize / 2, id, safeScale);
    else if (kind == 2)
        drawFoodById32(drawX + pxSize / 2, drawY + pxSize / 2, id, safeScale);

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
    const int iconScale = (boughtKind == 2) ? 2 : 3;
    int iconCx = sqX + sqSize / 2;
    int iconCy = sqY + sqSize / 2 + bobY;

    canvas.setClipRect(sqX + 4, sqY + 4, sqSize - 8, sqSize - 8);
    drawFadingPixelIcon8(boughtKind, boughtId, iconCx, iconCy, iconScale, fillCol, fadeT);
    canvas.clearClipRect();

    canvas.setTextSize(1);
}

// 商店頁面：2-Column 1x1 Grid（Card 在底層，Top 銀包餘額在最上層不被蓋住）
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

    ShopCardEntry entries[SHOP_MAX_CARDS];
    int cardCount = buildShopEntries(entries);

    menuScrollY = constrain(menuScrollY, 0, getCardGridMaxScrollY(cardCount));

    // 1. 先畫底層 2-Column 1x1 Grid Cards
    canvas.setClipRect(0, GRID_LIST_TOP, 230, GRID_LIST_H + 4);
    for (int i = 0; i < cardCount; i++)
    {
        int cx, cy, cw, ch;
        getGridCardRect(i, menuScrollY, cx, cy, cw, ch);
        if (cy + ch + 4 < GRID_LIST_TOP || cy > GRID_LIST_BOTTOM + 4)
            continue;

        bool canAfford = (myPet.coins >= entries[i].price);
        char priceBuf[12];
        snprintf(priceBuf, sizeof(priceBuf), "$%d", entries[i].price);

        drawSquareGridCard(cx, cy, cw, ch,
                           entries[i].kind, entries[i].id,
                           entries[i].name, nullptr, priceBuf,
                           canAfford, false, animFrame);
    }
    canvas.clearClipRect();

    // 2. 用背景圖裁切頂部 Header 區（0..45），徹底清掉往上捲動殘留的卡片像素，再畫餘額徽章
    canvas.setClipRect(0, 0, 240, GRID_LIST_TOP);
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);
    canvas.clearClipRect();

    canvas.fillRoundRect(48, 17, 144, 24, 10, tft.color565(34, 76, 146));
    canvas.fillRoundRect(48, 14, 144, 24, 10, tft.color565(248, 250, 252));
    canvas.drawRoundRect(48, 14, 144, 24, 10, tft.color565(135, 178, 220));
    char coinBuf[16];
    snprintf(coinBuf, sizeof(coinBuf), "$%d", myPet.coins);
    int coinW = (int)strlen(coinBuf) * 12;
    canvas.setTextWrap(false);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(48 + (144 - coinW) / 2, 18);
    canvas.print(coinBuf);

    drawGridScrollBar(cardCount);

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
    canvas.setTextSize(1);
}

// 輔助：收集 FEED 頁面所有可顯示項目（道具 + 全部有效食物），供渲染與觸控共用
struct FeedGridEntry
{
    int kind; // 1: STEROID, 2: TEST, 3: TONIC, 4: FOOD
    int id;   // foodId when kind == 4
};

inline int buildFeedGridEntries(FeedGridEntry *outEntries, int maxEntries)
{
    int count = 0;
    if (myPet.steroidQty > 0 && count < maxEntries)
        outEntries[count++] = {1, STEROID_ITEM_ID};
    if (myPet.testQty > 0 && count < maxEntries)
        outEntries[count++] = {2, TEST_ITEM_ID};
    if (myPet.hairTonicQty > 0 && count < maxEntries)
        outEntries[count++] = {3, HAIR_TONIC_ITEM_ID};

    for (int fid = 0; fid < FOOD_ITEM_COUNT && count < maxEntries; ++fid)
    {
        if (myPet.foodQty[fid] > 0)
        {
            outEntries[count++] = {4, fid};
        }
    }
    return count;
}

// FEED 頁面：2-Column 1x1 Grid 顯示現有食物（全部 FOOD_ITEM_COUNT）與道具
inline void renderFeedSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    static const int MAX_FEED_CARDS = 4 + FOOD_ITEM_COUNT;
    FeedGridEntry entries[MAX_FEED_CARDS];
    int totalListCount = buildFeedGridEntries(entries, MAX_FEED_CARDS);

    if (totalListCount == 0)
    {
        canvas.fillRoundRect(18, 96, 204, 44, 12, tft.color565(34, 76, 146));
        canvas.fillRoundRect(18, 93, 204, 44, 12, tft.color565(248, 250, 252));
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_BLACK);
        canvas.setCursor(36, 110);
        canvas.print("NO FOOD IN BAG");
    }
    else
    {
        menuScrollY = constrain(menuScrollY, 0, getCardGridMaxScrollY(totalListCount));
        canvas.setClipRect(0, GRID_LIST_TOP, 230, GRID_LIST_H + 4);

        for (int i = 0; i < totalListCount; i++)
        {
            int cx, cy, cw, ch;
            getGridCardRect(i, menuScrollY, cx, cy, cw, ch);
            if (cy + ch + 4 < GRID_LIST_TOP || cy > GRID_LIST_BOTTOM + 4)
                continue;

            const FeedGridEntry &e = entries[i];
            if (e.kind == 1)
            {
                char qtyBuf[8];
                snprintf(qtyBuf, sizeof(qtyBuf), "x%d", myPet.steroidQty);
                drawSquareGridCard(cx, cy, cw, ch, 3, STEROID_ITEM_ID,
                                   "STEROID", "HAIR -1LV", qtyBuf,
                                   canUseEnhancer(myPet.stage), false, animFrame);
            }
            else if (e.kind == 2)
            {
                char qtyBuf[8];
                snprintf(qtyBuf, sizeof(qtyBuf), "x%d", myPet.testQty);
                drawSquareGridCard(cx, cy, cw, ch, 4, TEST_ITEM_ID,
                                   "TEST", "HAIR -1LV", qtyBuf,
                                   canUseEnhancer(myPet.stage), false, animFrame);
            }
            else if (e.kind == 3)
            {
                char qtyBuf[8];
                snprintf(qtyBuf, sizeof(qtyBuf), "x%d", myPet.hairTonicQty);
                drawSquareGridCard(cx, cy, cw, ch, 5, HAIR_TONIC_ITEM_ID,
                                   "TONIC", "HAIR +1LV", qtyBuf,
                                   true, false, animFrame);
            }
            else
            {
                int fid = e.id;
                char qtyBuf[8];
                snprintf(qtyBuf, sizeof(qtyBuf), "x%d", myPet.foodQty[fid]);
                char subBuf[16];
                snprintf(subBuf, sizeof(subBuf), "+%d HUN", getFoodHungerGain(fid));
                drawSquareGridCard(cx, cy, cw, ch, 2, fid,
                                   getFoodName(fid), subBuf, qtyBuf,
                                   true, false, animFrame);
            }
        }
        canvas.clearClipRect();

        // 蓋回頂部 0..GRID_LIST_TOP 背景，防止卡片往上捲出頂界
        canvas.setClipRect(0, 0, 240, GRID_LIST_TOP);
        canvas.pushImage(0, 0, 240, 280, bgMenu240x280);
        canvas.clearClipRect();

        drawGridScrollBar(totalListCount);
    }

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}
// PLAY / WORKOUT 頁面：2-Column Square Grid 顯示 Bag 已持有器材/道具
inline void renderPlayItemSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    int bagIds[MAX_BAG_ITEMS];
    int bagCount = 0;
    for (int i = 0; i < MAX_BAG_ITEMS; i++)
    {
        int id = myPet.bagItems[i];
        if (id >= 1 && id != STEROID_ITEM_ID && id != HAIR_TONIC_ITEM_ID && id != TEST_ITEM_ID)
        {
            bagIds[bagCount++] = id;
        }
    }

    if (bagCount == 0)
    {
        canvas.fillRoundRect(18, 96, 204, 44, 12, tft.color565(34, 76, 146));
        canvas.fillRoundRect(18, 93, 204, 44, 12, tft.color565(248, 250, 252));
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_BLACK);
        const char *emptyMsg = "NO EQUIPMENTS IN BAG";
        int msgW = (int)strlen(emptyMsg) * 6;
        canvas.setCursor(120 - msgW / 2, 110);
        canvas.print(emptyMsg);
    }
    else
    {
        menuScrollY = constrain(menuScrollY, 0, getCardGridMaxScrollY(bagCount));
        canvas.setClipRect(0, GRID_LIST_TOP, 230, GRID_LIST_H + 4);

        for (int i = 0; i < bagCount; i++)
        {
            int cx, cy, cw, ch;
            getGridCardRect(i, menuScrollY, cx, cy, cw, ch);
            if (cy + ch + 4 < GRID_LIST_TOP || cy > GRID_LIST_BOTTOM + 4)
                continue;

            int id = bagIds[i];
            char subBuf[16];
            snprintf(subBuf, sizeof(subBuf), "+%d EVO", getWorkoutEvoGain(id));
            drawSquareGridCard(cx, cy, cw, ch, 1, id,
                               getWorkoutName(id), subBuf, nullptr,
                               true, false, animFrame);
        }
        canvas.clearClipRect();

        // 蓋回頂部 0..GRID_LIST_TOP 背景，防止卡片往上捲出頂界
        canvas.setClipRect(0, 0, 240, GRID_LIST_TOP);
        canvas.pushImage(0, 0, 240, 280, bgMenu240x280);
        canvas.clearClipRect();

        drawGridScrollBar(bagCount);
    }

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}