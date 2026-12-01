#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <string.h>
#include "sprites.h"
#include "bg_menu.h"

static const int MAX_BAG_ITEMS = 4;
static const int FOOD_COUNT = 4;

struct PetData
{
    bool initialized = false;
    int type = 0;  // 0: CAT, 1: DOG, 2: LIFTER
    int stage = 0; // 0..4 五個進化/體態階段
    char name[12] = "MOCHI";
    int hunger = 80;
    int happiness = 80;
    int coins = 2000;
    int bagItems[MAX_BAG_ITEMS] = {0, 0, 0, 0};
    int foodQty[FOOD_COUNT] = {0, 0, 0, 0};
};

extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern int animFrame;
extern int lastBoughtSlotIdx;
extern unsigned long lastBoughtAnimMs;

// 共用垂直捲動參數（由 main.cpp 定義）
// extern int menuScrollY;
// extern const int MENU_LIST_TOP;
// extern const int MENU_LIST_BOTTOM;
// extern const int MENU_LIST_H;
// extern const int MENU_ITEM_H;
// 共用垂直捲動列表參數（可視高度 186px）
static const int MENU_LIST_TOP = 38;
static const int MENU_LIST_BOTTOM = 224;
static const int MENU_LIST_H = MENU_LIST_BOTTOM - MENU_LIST_TOP; // 186px
static const int MENU_ITEM_H = 48;
static const int MENU_ITEM_GAP = 4;
static const int MENU_ITEM_STEP = MENU_ITEM_H + MENU_ITEM_GAP; // 52px
extern int getFoodHungerGain(int foodId);
extern int menuScrollY;

inline int getMaxMenuScrollY(int itemCount)
{
    if (itemCount <= 0)
        return 0;
    int totalH = itemCount * MENU_ITEM_STEP - MENU_ITEM_GAP;
    return max(0, totalH - MENU_LIST_H);
}

inline void drawMenuScrollBar(int itemCount)
{
    int maxScroll = getMaxMenuScrollY(itemCount);
    if (maxScroll <= 0)
        return;

    int trackX = 232;
    int trackY = MENU_LIST_TOP + 2;
    int trackH = MENU_LIST_H - 4;
    int thumbH = max(20, (trackH * MENU_LIST_H) / (maxScroll + MENU_LIST_H));
    int thumbY = trackY + ((trackH - thumbH) * menuScrollY) / maxScroll;

    canvas.fillRoundRect(trackX, trackY, 4, trackH, 2, tft.color565(28, 36, 50));
    canvas.fillRoundRect(trackX, thumbY, 4, thumbH, 2, TFT_CYAN);
}

extern int getMaxMenuScrollY(int itemCount);
extern void drawMenuScrollBar(int itemCount);

extern const char *getItemName(int itemId);
extern int getItemCost(int itemId);
extern bool hasItemInBag(int itemId);
extern const char *getFoodName(int foodId);
extern int getFoodCost(int foodId);

struct ShopCardEntry
{
    int kind; // 1: 永久道具, 2: 食物
    int id;   // itemId 或 foodId
    const char *name;
    int price;
    bool owned;
};

inline void buildShopEntries(ShopCardEntry entries[4])
{
    bool isHuman = (myPet.type == 2);
    int item1 = isHuman ? 3 : 1;
    int item2 = isHuman ? 4 : 2;
    int food1 = isHuman ? 2 : 0;
    int food2 = isHuman ? 3 : 1;

    entries[0] = {1, item1, getItemName(item1), getItemCost(item1), hasItemInBag(item1)};
    entries[1] = {1, item2, getItemName(item2), getItemCost(item2), hasItemInBag(item2)};
    entries[2] = {2, food1, getFoodName(food1), getFoodCost(food1), false};
    entries[3] = {2, food2, getFoodName(food2), getFoodCost(food2), false};
}

// 2 欄 Grid，每 Row 高度 68px、間距 6px（步進 74px），可視區 186px 可顯示 2.5 Row
static const int SHOP_CARD_W = 104;
static const int SHOP_CARD_H = 68;
static const int SHOP_ROW_GAP = 6;
static const int SHOP_ROW_STEP = SHOP_CARD_H + SHOP_ROW_GAP; // 74px
static const int SHOP_COL_X[2] = {12, 124};
static const int SHOP_GRID_TOP = 38;
static const int SHOP_GRID_BOTTOM = 224;
static const int SHOP_GRID_H = SHOP_GRID_BOTTOM - SHOP_GRID_TOP; // 186px (≈ 2.5 rows)

inline int getShopMaxScrollY(int totalRows = 2)
{
    int totalH = totalRows * SHOP_ROW_STEP - SHOP_ROW_GAP;
    return max(0, totalH - SHOP_GRID_H);
}

inline void formatCardTitle(const char *raw, char out[9])
{
    if (strcmp(raw, "TREADMILL") == 0)
    {
        strcpy(out, "TREADML");
        return;
    }
    strncpy(out, raw, 8);
    out[8] = '\0';
}

inline void drawShopCard(int slotIdx, int x, int y, const ShopCardEntry &entry,
                         bool playBoughtAnim, int frame)
{
    int bobY = 0;
    uint16_t borderCol = tft.color565(225, 155, 55);

    if (playBoughtAnim)
    {
        bobY = (frame % 2 == 0) ? -2 : 0;
        borderCol = TFT_GREEN;
    }
    else if (entry.owned)
    {
        borderCol = TFT_CYAN;
    }

    int cy = y + bobY;
    canvas.fillRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, 8, tft.color565(28, 34, 48));
    canvas.drawRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, 8, borderCol);

    canvas.setClipRect(x + 2, cy + 2, SHOP_CARD_W - 4, SHOP_CARD_H - 4);

    // 左側放 8x8 * 3 = 24x24 圖示，右側放名稱與價格/狀態
    const int iconScale = 3;
    const int iconPx = 8 * iconScale;
    int iconX = x + 6;
    int iconY = cy + (SHOP_CARD_H - iconPx) / 2;
    if (entry.kind == 1)
    {
        drawItemIcon8(iconX, iconY, entry.id, iconScale);
    }
    else
    {
        drawFoodIcon8(iconX, iconY, entry.id, iconScale);
    }

    char titleBuf[9];
    formatCardTitle(entry.name, titleBuf);

    canvas.setTextWrap(false);
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(x + 36, cy + 12);
    canvas.print(titleBuf);

    int footY = cy + 34;
    if (playBoughtAnim)
    {
        const char *animTxt = (frame % 2 == 0) ? "BOUGHT!" : "OK!";
        canvas.setTextSize(2);
        canvas.setTextColor(TFT_GREEN);
        canvas.setCursor(x + 36, footY);
        canvas.print(animTxt);

        int sparkY = cy + 6 - ((frame % 3) * 2);
        canvas.fillRect(x + SHOP_CARD_W - 12, max(cy + 4, sparkY), 6, 6, TFT_YELLOW);
    }
    else if (entry.owned)
    {
        canvas.setTextSize(2);
        canvas.setTextColor(TFT_CYAN);
        canvas.setCursor(x + 36, footY);
        canvas.print("OWNED");
    }
    else
    {
        char priceBuf[12];
        snprintf(priceBuf, sizeof(priceBuf), "$%d", entry.price);
        canvas.setTextSize(2);
        canvas.setTextColor(TFT_YELLOW);
        canvas.setCursor(x + 36, footY);
        canvas.print(priceBuf);
    }

    canvas.clearClipRect();
    canvas.setTextSize(1);
    (void)slotIdx;
}

inline void drawShopScrollBar(int totalRows = 2)
{
    int maxScroll = getShopMaxScrollY(totalRows);
    if (maxScroll <= 0)
        return;

    int trackX = 232;
    int trackY = SHOP_GRID_TOP + 2;
    int trackH = SHOP_GRID_H - 4;
    int thumbH = max(20, (trackH * SHOP_GRID_H) / (maxScroll + SHOP_GRID_H));
    int thumbY = trackY + ((trackH - thumbH) * menuScrollY) / maxScroll;

    canvas.fillRoundRect(trackX, trackY, 4, trackH, 2, tft.color565(28, 36, 50));
    canvas.fillRoundRect(trackX, thumbY, 4, thumbH, 2, TFT_CYAN);
}

inline void renderItemSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    canvas.fillRoundRect(24, 6, 192, 26, 8, tft.color565(14, 20, 32));
    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(44, 11);
    canvas.print("SHOP");

    canvas.setTextSize(2);
    canvas.setTextColor(TFT_YELLOW);
    canvas.setCursor(124, 11);
    canvas.printf("$%d", myPet.coins);

    ShopCardEntry entries[4];
    buildShopEntries(entries);

    unsigned long now = millis();
    bool animActive = (lastBoughtSlotIdx >= 0 && (now - lastBoughtAnimMs < 1300));
    if (!animActive && lastBoughtSlotIdx >= 0)
    {
        lastBoughtSlotIdx = -1;
    }

    const int totalRows = 2;
    menuScrollY = constrain(menuScrollY, 0, getShopMaxScrollY(totalRows));

    canvas.setClipRect(10, SHOP_GRID_TOP, 218, SHOP_GRID_H);
    for (int i = 0; i < 4; i++)
    {
        int col = i % 2;
        int row = i / 2;
        int cy = SHOP_GRID_TOP + row * SHOP_ROW_STEP - menuScrollY;
        if (cy + SHOP_CARD_H < SHOP_GRID_TOP || cy > SHOP_GRID_BOTTOM)
            continue;

        bool playThis = (animActive && lastBoughtSlotIdx == i);
        drawShopCard(i, SHOP_COL_X[col], cy, entries[i], playThis, animFrame);
    }
    canvas.clearClipRect();

    drawShopScrollBar(totalRows);

    canvas.fillRoundRect(60, 232, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 242);
    canvas.print("BACK");
}

inline void renderFeedSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    canvas.fillRoundRect(36, 6, 168, 26, 8, tft.color565(14, 20, 32));
    canvas.setTextColor(TFT_YELLOW);
    canvas.setTextSize(2);
    canvas.setCursor(74, 11);
    canvas.print("FEED");

    bool isHuman = (myPet.type == 2);
    int foodIds[2] = {isHuman ? 2 : 0, isHuman ? 3 : 1};
    int validFoods[2];
    int validCount = 0;
    for (int i = 0; i < 2; i++)
    {
        if (myPet.foodQty[foodIds[i]] > 0)
        {
            validFoods[validCount++] = foodIds[i];
        }
    }

    if (validCount == 0)
    {
        canvas.fillRoundRect(22, 92, 196, 48, 10, tft.color565(16, 24, 38));
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_LIGHTGREY);
        canvas.setCursor(42, 112);
        canvas.print("NO FOOD IN BAG (BUY IN ITEM)");
    }
    else
    {
        menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(validCount));
        canvas.setClipRect(16, MENU_LIST_TOP, 208, MENU_LIST_H);
        for (int i = 0; i < validCount; i++)
        {
            int fid = validFoods[i];
            int iy = MENU_LIST_TOP + i * MENU_ITEM_STEP - menuScrollY;
            if (iy + MENU_ITEM_H < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM)
                continue;

            canvas.fillRoundRect(22, iy, 196, MENU_ITEM_H, 10, tft.color565(24, 34, 52));
            canvas.drawRoundRect(22, iy, 196, MENU_ITEM_H, 10, tft.color565(235, 155, 65));
            drawFoodIcon8(46, iy + 24, fid, 3);

            canvas.setTextSize(2);
            canvas.setTextColor(TFT_WHITE);
            canvas.setCursor(70, iy + 8);
            canvas.print(getFoodName(fid));

            canvas.setTextSize(1);
            canvas.setTextColor(TFT_CYAN);
            canvas.setCursor(70, iy + 30);
            canvas.printf("QTY: x%d  +%d HUN", myPet.foodQty[fid], getFoodHungerGain(fid));
        }
        canvas.clearClipRect();
        drawMenuScrollBar(validCount);
    }

    canvas.fillRoundRect(60, 232, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 242);
    canvas.print("BACK");
}

inline void renderPlayItemSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    canvas.fillRoundRect(24, 6, 192, 26, 8, tft.color565(14, 20, 32));
    canvas.setTextColor(TFT_GREEN);
    canvas.setTextSize(2);
    canvas.setCursor(myPet.type == 2 ? 66 : 86, 11);
    canvas.print(myPet.type == 2 ? "WORKOUT" : "PLAY");

    int bagIds[MAX_BAG_ITEMS];
    int bagCount = 0;
    for (int i = 0; i < MAX_BAG_ITEMS; i++)
    {
        if (myPet.bagItems[i] > 0)
        {
            bagIds[bagCount++] = myPet.bagItems[i];
        }
    }
    int totalItems = bagCount + 1;
    menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(totalItems));

    canvas.setClipRect(16, MENU_LIST_TOP, 208, MENU_LIST_H);
    for (int i = 0; i < totalItems; i++)
    {
        int iy = MENU_LIST_TOP + i * MENU_ITEM_STEP - menuScrollY;
        if (iy + MENU_ITEM_H < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM)
            continue;

        if (i < bagCount)
        {
            int id = bagIds[i];
            canvas.fillRoundRect(22, iy, 196, MENU_ITEM_H, 10, tft.color565(24, 38, 52));
            canvas.drawRoundRect(22, iy, 196, MENU_ITEM_H, 10, tft.color565(80, 210, 140));
            drawItemIcon8(46, iy + 24, id, 3);

            canvas.setTextSize(2);
            canvas.setTextColor(TFT_WHITE);
            canvas.setCursor(70, iy + 16);
            canvas.print(getItemName(id));
        }
        else
        {
            canvas.fillRoundRect(22, iy, 196, MENU_ITEM_H, 10, tft.color565(48, 62, 84));
            canvas.drawRoundRect(22, iy, 196, MENU_ITEM_H, 10, TFT_LIGHTGREY);
            canvas.setTextSize(2);
            canvas.setTextColor(TFT_WHITE);
            canvas.setCursor(44, iy + 16);
            canvas.print(myPet.type == 2 ? "FREE WORKOUT" : "JUST PLAY");
        }
    }
    canvas.clearClipRect();
    drawMenuScrollBar(totalItems);

    canvas.fillRoundRect(60, 232, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 242);
    canvas.print("BACK");
}