#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <string.h>
#include <stdio.h>
#include "sprites.h"
#include "bg_menu.h"

static const int MAX_BAG_ITEMS = 4;
static const int FOOD_COUNT = 8;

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
    int foodQty[FOOD_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0};
};

extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern int animFrame;
extern int lastBoughtSlotIdx;
extern unsigned long lastBoughtAnimMs;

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

    // 1. 藍色 Shadow（往下偏移 3px）
    canvas.fillRoundRect(x, y + shadowDy, w, h, radius, shadowCol);

    // 2. 白底圓邊主體
    canvas.fillRoundRect(x, y, w, h, radius, fillCol);
    canvas.drawRoundRect(x, y, w, h, radius, borderCol);

    // 3. 若此 ItemCard 載入 reset_anim.h 的四行下降置中文字動畫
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
        int textW = (int)strlen(title) * 12; // TextSize 2 每字寬 12px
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
    int id;   // itemId (1..8) 或 foodId (0..7)
    const char *name;
    int price;
    bool owned;
};

static const int SHOP_CARD_COUNT = 8;

inline void buildShopEntries(ShopCardEntry entries[SHOP_CARD_COUNT])
{
    int itemIds[4];
    int foodIds[4];
    getRoleItemIds(myPet.type, itemIds);
    getRoleFoodIds(myPet.type, foodIds);

    for (int i = 0; i < 4; i++)
    {
        int id = itemIds[i];
        entries[i] = {1, id, getItemName(id), getItemCost(id), hasItemInBag(id)};
    }

    for (int i = 0; i < 4; i++)
    {
        int fid = foodIds[i];
        entries[4 + i] = {2, fid, getFoodName(fid), getFoodCost(fid), false};
    }
}

// 商店 FullWidth Card 尺寸（白底圓邊＋藍色 Shadow＋黑字，外圍左右 16px Padding）
static const int SHOP_CARD_X = 18;
static const int SHOP_CARD_W = 196;
static const int SHOP_CARD_H = 50;
static const int SHOP_CARD_GAP = 7;
static const int SHOP_CARD_STEP = SHOP_CARD_H + SHOP_CARD_GAP; // 57px
static const int SHOP_LIST_TOP = 46;
static const int SHOP_LIST_BOTTOM = 218;
static const int SHOP_LIST_H = SHOP_LIST_BOTTOM - SHOP_LIST_TOP; // 172px

inline int getShopMaxScrollY(int totalItems = SHOP_CARD_COUNT)
{
    if (totalItems <= 0)
        return 0;
    int totalH = totalItems * SHOP_CARD_STEP - SHOP_CARD_GAP;
    return max(0, totalH - SHOP_LIST_H);
}

inline void drawShopFullWidthCard(int slotIdx, int x, int y, const ShopCardEntry &entry,
                                  bool playBoughtAnim, int frame)
{
    int bobY = playBoughtAnim ? ((frame % 2 == 0) ? -2 : 0) : 0;
    int cy = y + bobY;
    int radius = 14;
    const int shadowDy = 3;

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t fillCol = tft.color565(248, 250, 252);
    uint16_t borderCol = playBoughtAnim ? tft.color565(25, 155, 75) : tft.color565(135, 178, 220);

    // 藍色 Shadow
    canvas.fillRoundRect(x, cy + shadowDy, SHOP_CARD_W, SHOP_CARD_H, radius, shadowCol);

    // 白底圓邊主體
    canvas.fillRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, radius, fillCol);
    canvas.drawRoundRect(x, cy, SHOP_CARD_W, SHOP_CARD_H, radius, borderCol);

    canvas.setClipRect(x + 4, cy + 2, SHOP_CARD_W - 8, SHOP_CARD_H - 2);
    canvas.setTextWrap(false);

    // 左側圖示（8x8 * 3 = 24x24）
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

    // 品名（黑字）
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(x + 40, cy + 9);
    canvas.print(entry.name);

    // 副標或狀態（黑字／已購提示／食物庫存）
    canvas.setTextSize(1);
    if (playBoughtAnim)
    {
        canvas.setTextColor(tft.color565(20, 130, 60));
        canvas.setCursor(x + 40, cy + 31);
        canvas.print((frame % 2 == 0) ? "BOUGHT!" : "ADDED!");
    }
    else if (entry.kind == 1 && entry.owned)
    {
        canvas.setTextColor(tft.color565(34, 76, 146));
        canvas.setCursor(x + 40, cy + 31);
        canvas.print("OWNED");
    }
    else if (entry.kind == 2)
    {
        canvas.setTextColor(tft.color565(34, 76, 146));
        canvas.setCursor(x + 40, cy + 31);
        canvas.printf("FOOD  x%d", myPet.foodQty[entry.id]);
    }
    else
    {
        canvas.setTextColor(TFT_BLACK);
        canvas.setCursor(x + 40, cy + 31);
        canvas.print("ITEM");
    }

    // 右側價格（黑字）
    char priceBuf[12];
    snprintf(priceBuf, sizeof(priceBuf), "$%d", entry.price);
    int priceW = (int)strlen(priceBuf) * 12;
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(x + SHOP_CARD_W - priceW - 10, cy + (SHOP_CARD_H - 16) / 2);
    canvas.print(priceBuf);

    canvas.clearClipRect();
    canvas.setTextSize(1);
    (void)slotIdx;
}

inline void drawShopScrollBar(int totalItems = SHOP_CARD_COUNT)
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
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    // 商店頂部只顯示錢包剩額（白底圓邊＋藍色 Shadow＋黑字，頂部 14px Padding）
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

    ShopCardEntry entries[SHOP_CARD_COUNT];
    buildShopEntries(entries);

    unsigned long now = millis();
    bool animActive = (lastBoughtSlotIdx >= 0 && (now - lastBoughtAnimMs < 1300));
    if (!animActive && lastBoughtSlotIdx >= 0)
    {
        lastBoughtSlotIdx = -1;
    }

    menuScrollY = constrain(menuScrollY, 0, getShopMaxScrollY(SHOP_CARD_COUNT));

    canvas.setClipRect(16, SHOP_LIST_TOP, 204, SHOP_LIST_H + 3);
    for (int i = 0; i < SHOP_CARD_COUNT; i++)
    {
        int cy = SHOP_LIST_TOP + i * SHOP_CARD_STEP - menuScrollY;
        if (cy + SHOP_CARD_H + 3 < SHOP_LIST_TOP || cy > SHOP_LIST_BOTTOM + 3)
            continue;

        bool playThis = (animActive && lastBoughtSlotIdx == i);
        drawShopFullWidthCard(i, SHOP_CARD_X, cy, entries[i], playThis, animFrame);
    }
    canvas.clearClipRect();

    drawShopScrollBar(SHOP_CARD_COUNT);

    canvas.fillRoundRect(60, 228, 120, 36, 10, tft.color565(140, 45, 55));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 238);
    canvas.print("BACK");
}

inline void renderFeedSelectPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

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

    if (validCount == 0)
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
        menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(validCount));
        canvas.setClipRect(16, MENU_LIST_TOP, 204, MENU_LIST_H + 3);
        for (int i = 0; i < validCount; i++)
        {
            int fid = validFoods[i];
            int iy = MENU_LIST_TOP + i * MENU_ITEM_STEP - menuScrollY;
            if (iy + MENU_ITEM_H + 3 < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM + 3)
                continue;

            char subBuf[24];
            snprintf(subBuf, sizeof(subBuf), "QTY x%d  +%d HUN", myPet.foodQty[fid], getFoodHungerGain(fid));
            drawPillMenuCard(18, iy, 196, MENU_ITEM_H, getFoodName(fid), subBuf, true, 2, fid);
        }
        canvas.clearClipRect();
        drawMenuScrollBar(validCount);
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
        if (myPet.bagItems[i] > 0)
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