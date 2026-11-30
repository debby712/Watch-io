#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <string.h>
#include "sprites.h"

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

// 維持原本 2x2 卡片尺寸（240x280 螢幕）
static const int SHOP_CARD_W = 104;
static const int SHOP_CARD_H = 84;
static const int SHOP_COL_X[2] = {12, 124};
static const int SHOP_ROW_Y[2] = {38, 128};

// 確保在 TextSize(2)（每字 12px 寬）下最多 8 字元，絕不超出 104px 卡片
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
        bobY = (frame % 2 == 0) ? -3 : 0;
        borderCol = TFT_GREEN;
    }
    else if (entry.owned)
    {
        borderCol = TFT_CYAN;
    }

    int cy = y + bobY;
    canvas.fillRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, 8, tft.color565(38, 44, 58));
    canvas.drawRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, 8, borderCol);

    // 限定繪圖裁切區在卡片內框中，保證圖與字都不會跑出 Card 外
    canvas.setClipRect(x + 2, cy + 2, SHOP_CARD_W - 4, SHOP_CARD_H - 4);

    // 1. 放大圖示（8x8 * 4 = 32x32）
    const int iconScale = 4;
    const int iconPx = 8 * iconScale;
    int iconX = x + (SHOP_CARD_W - iconPx) / 2;
    int iconY = cy + 4;
    if (entry.kind == 1)
    {
        drawItemIcon8(iconX, iconY, entry.id, iconScale);
    }
    else
    {
        drawFoodIcon8(iconX, iconY, entry.id, iconScale);
    }

    // 2. 放大名稱（TextSize 2：字寬 12px、字高 16px）
    char titleBuf[9];
    formatCardTitle(entry.name, titleBuf);
    int titleW = (int)strlen(titleBuf) * 12;
    int titleX = x + (SHOP_CARD_W - titleW) / 2;

    canvas.setTextWrap(false);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(max(x + 4, titleX), cy + 41);
    canvas.print(titleBuf);

    // 3. 放大價錢 或 已購入動畫（TextSize 2）
    int footY = cy + 62;
    if (playBoughtAnim)
    {
        const char *animTxt = (frame % 2 == 0) ? "BOUGHT!" : "OK!";
        int txtW = (int)strlen(animTxt) * 12;
        int txtX = x + (SHOP_CARD_W - txtW) / 2;
        canvas.setTextColor(TFT_GREEN);
        canvas.setCursor(max(x + 4, txtX), footY);
        canvas.print(animTxt);

        // 角落閃爍特效
        int sparkY = cy + 6 - ((frame % 3) * 2);
        canvas.fillRect(x + SHOP_CARD_W - 13, max(cy + 4, sparkY), 6, 6, TFT_YELLOW);
    }
    else if (entry.owned)
    {
        const char *ownTxt = "OWNED";
        int txtW = (int)strlen(ownTxt) * 12;
        int txtX = x + (SHOP_CARD_W - txtW) / 2;
        canvas.setTextColor(TFT_CYAN);
        canvas.setCursor(max(x + 4, txtX), footY);
        canvas.print(ownTxt);
    }
    else
    {
        char priceBuf[12];
        snprintf(priceBuf, sizeof(priceBuf), "$%d", entry.price);
        int txtW = (int)strlen(priceBuf) * 12;
        int txtX = x + (SHOP_CARD_W - txtW) / 2;
        canvas.setTextColor(TFT_YELLOW);
        canvas.setCursor(max(x + 4, txtX), footY);
        canvas.print(priceBuf);
    }

    // 還原全螢幕裁切區與字體大小
    canvas.clearClipRect();
    canvas.setTextSize(1);
    (void)slotIdx;
}

inline void renderItemSelectPage()
{
    canvas.fillScreen(tft.color565(26, 31, 42));

    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(52, 10);
    canvas.print("SHOP");

    canvas.setTextSize(2);
    canvas.setTextColor(TFT_YELLOW);
    canvas.setCursor(138, 10);
    canvas.printf("$%d", myPet.coins);

    ShopCardEntry entries[4];
    buildShopEntries(entries);

    unsigned long now = millis();
    bool animActive = (lastBoughtSlotIdx >= 0 && (now - lastBoughtAnimMs < 1300));
    if (!animActive && lastBoughtSlotIdx >= 0)
    {
        lastBoughtSlotIdx = -1;
    }

    for (int i = 0; i < 4; i++)
    {
        int col = i % 2;
        int row = i / 2;
        bool playThis = (animActive && lastBoughtSlotIdx == i);
        drawShopCard(i, SHOP_COL_X[col], SHOP_ROW_Y[row], entries[i], playThis, animFrame);
    }

    canvas.fillRoundRect(60, 224, 120, 38, 10, tft.color565(70, 80, 105));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 236);
    canvas.print("BACK");
}

inline void renderFeedSelectPage()
{
    canvas.fillScreen(tft.color565(26, 31, 42));

    canvas.setTextColor(TFT_ORANGE);
    canvas.setTextSize(2);
    canvas.setCursor(74, 14);
    canvas.print("FEED");

    bool isHuman = (myPet.type == 2);
    int foodIds[2] = {isHuman ? 2 : 0, isHuman ? 3 : 1};

    int shown = 0;
    for (int i = 0; i < 2; i++)
    {
        int fid = foodIds[i];
        int qty = myPet.foodQty[fid];
        if (qty <= 0)
            continue;

        int by = 56 + shown * 68;
        canvas.fillRoundRect(18, by, 204, 48, 10, tft.color565(45, 52, 68));
        drawFoodIcon8(28, by + 12, fid, 3);

        canvas.setTextSize(2);
        canvas.setTextColor(TFT_WHITE);
        canvas.setCursor(62, by + 16);
        canvas.print(getFoodName(fid));

        canvas.setTextSize(1);
        canvas.setTextColor(TFT_YELLOW);
        canvas.setCursor(168, by + 20);
        canvas.printf("x%d", qty);
        shown++;
    }

    if (shown == 0)
    {
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_LIGHTGREY);
        canvas.setCursor(44, 118);
        canvas.print("NO FOOD IN BAG (BUY IN ITEM)");
    }

    canvas.fillRoundRect(60, 220, 120, 38, 10, tft.color565(70, 80, 105));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 232);
    canvas.print("BACK");
}

inline void renderPlayItemSelectPage()
{
    canvas.fillScreen(tft.color565(26, 31, 42));

    canvas.setTextColor(TFT_GREEN);
    canvas.setTextSize(2);
    canvas.setCursor(46, 12);
    canvas.print(myPet.type == 2 ? "WORKOUT" : "PLAY");

    int row = 0;
    for (int i = 0; i < MAX_BAG_ITEMS; i++)
    {
        int id = myPet.bagItems[i];
        if (id <= 0)
            continue;

        int by = 44 + row * 38;
        canvas.fillRoundRect(18, by, 204, 32, 8, tft.color565(45, 52, 68));
        drawItemIcon8(26, by + 4, id, 3);

        canvas.setTextSize(1);
        canvas.setTextColor(TFT_WHITE);
        canvas.setCursor(60, by + 12);
        canvas.print(getItemName(id));
        row++;
    }

    canvas.fillRoundRect(18, 176, 204, 36, 8, tft.color565(55, 110, 90));
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(76, 190);
    canvas.print(myPet.type == 2 ? "BODYWEIGHT" : "FREE PLAY");

    canvas.fillRoundRect(60, 220, 120, 38, 10, tft.color565(70, 80, 105));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 232);
    canvas.print("BACK");
}