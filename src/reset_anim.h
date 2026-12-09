#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <string.h>
#include "ui_cards.h"

extern LGFX tft;
extern LGFX_Sprite canvas;
extern Preferences prefs;
extern PetData myPet;
extern const uint16_t bgMenu240x280[];

extern int activePlayItem;
extern int lastBoughtSlotIdx;
extern unsigned long elapsedStageMs;
extern String currentAction;
extern int animFrame;
extern int petDistance;
extern int nameCharIdx;
extern bool confirmResetPet;
extern unsigned long lastAnimTime;

extern void resetMenuScroll();
extern void savePet();
extern void markMainScreenDirty();

// ==========================================
// 1. 送禮出廠預設狀態（Factory Preset）
// ==========================================
static const int FACTORY_DEFAULT_COINS = 2000;
static const int FACTORY_DEFAULT_HUNGER = 80;
static const int FACTORY_DEFAULT_HAPPINESS = 80;
static const int FACTORY_DEFAULT_FOODS[FOOD_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0};

// ==========================================
// 2. 兩頁分段淡入／停留2秒／一起上移淡出（全數 textSize = 2）
// ==========================================
static const char *RESET_PAGE1_LINES[3] = {
    "Good Morning!",
    "In case",
    "I don't see ya"};
static const int RESET_PAGE1_LINE_COUNT = 3;

static const char *RESET_PAGE2_LINES[3] = {
    "Good Afternoon",
    "Good Evening",
    "And Good Night!"};
static const int RESET_PAGE2_LINE_COUNT = 3;

static bool resetGreetingAnimActive = false;
static unsigned long resetGreetingStartMs = 0;

// 時間軸常數（毫秒）：每行間隔 1 秒淡入，停留 2 秒後一起上移淡出
static const unsigned long GREETING_LINE_STEP_MS = 1000;
static const unsigned long GREETING_MOVE_MS = 650;
static const unsigned long GREETING_HOLD_MS = 2000;

// Page 1: lines 0, 1, 2
static const unsigned long P1_LINE0_START = 0;
static const unsigned long P1_LINE1_START = 2000;
static const unsigned long P1_LINE2_START = 2650;
static const unsigned long P1_HOLD_START = P1_LINE2_START + GREETING_MOVE_MS; // 2650ms
static const unsigned long P1_EXIT_START = P1_HOLD_START + GREETING_HOLD_MS;  // 4650ms
static const unsigned long P1_EXIT_END = P1_EXIT_START + GREETING_MOVE_MS;    // 5300ms

// Page 2: lines 0, 1, 2
static const unsigned long P2_LINE0_START = P1_EXIT_END;                            // 5300ms
static const unsigned long P2_LINE1_START = P2_LINE0_START + GREETING_LINE_STEP_MS; // 6300ms
static const unsigned long P2_LINE2_START = P2_LINE1_START + GREETING_LINE_STEP_MS; // 7300ms
static const unsigned long P2_HOLD_START = P2_LINE2_START + GREETING_MOVE_MS;       // 7950ms
static const unsigned long P2_EXIT_START = P2_HOLD_START + GREETING_HOLD_MS;        // 9950ms
static const unsigned long P2_EXIT_END = P2_EXIT_START + GREETING_MOVE_MS;          // 10600ms

static const unsigned long RESET_ANIM_DURATION_MS = P2_EXIT_END;

// // 重置出廠預設狀態，並回到選角色頁（STATE_SELECT）
// inline void resetPetToFactorySelect()
// {
//     prefs.begin("tamagotchi", false);
//     prefs.clear();
//     prefs.end();

//     myPet.initialized = false;
//     myPet.type = 2;
//     myPet.hairStage = HAIR_STAGE_FULL;
//     myPet.stage = 0;
//     memset(myPet.name, 0, sizeof(myPet.name));
//     strcpy(myPet.name, "MOCHI");
//     myPet.hunger = FACTORY_DEFAULT_HUNGER;
//     myPet.happiness = FACTORY_DEFAULT_HAPPINESS;
//     myPet.coins = FACTORY_DEFAULT_COINS;
//     memset(myPet.bagItems, 0, sizeof(myPet.bagItems));
//     for (int i = 0; i < FOOD_COUNT; i++)
//     {
//         myPet.foodQty[i] = FACTORY_DEFAULT_FOODS[i];
//     }

//     activePlayItem = 0;
//     lastBoughtSlotIdx = -1;
//     elapsedStageMs = 0;
//     currentAction = "IDLE";
//     animFrame = 0;
//     petDistance = 0;
//     nameCharIdx = 0;
//     confirmResetPet = false;
//     resetGreetingAnimActive = false;
//     resetMenuScroll();

//     savePet();
//     currentState = STATE_SELECT;
// }

static bool resetPendingSelect = false;

inline void resetPetToFactorySelect()
{
    prefs.begin("tamagotchi", false);
    prefs.clear();
    prefs.end();

    myPet.initialized = false;
    myPet.type = 2;
    myPet.hairStage = HAIR_STAGE_FULL;
    myPet.stage = 0;
    myPet.evoPoints = 0;
    myPet.fatigue = 0;
    myPet.steroidQty = 0;
    myPet.testQty = 0;
    myPet.hairTonicQty = 0;
    myPet.isNapping = false;
    myPet.napStartMs = 0;
    memset(myPet.name, 0, sizeof(myPet.name));
    strcpy(myPet.name, "MOCHI");
    myPet.hunger = FACTORY_DEFAULT_HUNGER;
    myPet.happiness = FACTORY_DEFAULT_HAPPINESS;
    myPet.coins = FACTORY_DEFAULT_COINS;
    memset(myPet.bagItems, 0, sizeof(myPet.bagItems));
    for (int i = 0; i < FOOD_COUNT; i++)
    {
        myPet.foodQty[i] = FACTORY_DEFAULT_FOODS[i];
    }

    activePlayItem = 0;
    lastBoughtSlotIdx = -1;
    elapsedStageMs = 0;
    currentAction = "IDLE";
    animFrame = 0;
    petDistance = 0;
    nameCharIdx = 0;
    confirmResetPet = false;
    resetPendingSelect = true;

    unsigned long tNow = millis();
    resetGreetingAnimActive = true;
    resetGreetingStartMs = tNow;
    lastAnimTime = tNow;
    resetMenuScroll();

    savePet();
    currentState = STATE_RESET_GREETING;
}
// 選好角色後啟動不可跳過的問候動畫
inline void startPostSelectGreetingAnim(unsigned long now)
{
    resetGreetingAnimActive = true;
    resetGreetingStartMs = now;
    lastAnimTime = now;
}

inline bool isResetGreetingAnimActive()
{
    return resetGreetingAnimActive;
}

static inline float clamp01(float v)
{
    if (v <= 0.0f)
        return 0.0f;
    if (v >= 1.0f)
        return 1.0f;
    return v;
}

static inline uint16_t blend565(uint16_t bgCol, uint16_t fgCol, float alpha)
{
    alpha = clamp01(alpha);
    int r0 = (bgCol >> 11) & 0x1F;
    int g0 = (bgCol >> 5) & 0x3F;
    int b0 = bgCol & 0x1F;

    int r1 = (fgCol >> 11) & 0x1F;
    int g1 = (fgCol >> 5) & 0x3F;
    int b1 = fgCol & 0x1F;

    int r = (int)(r0 + (r1 - r0) * alpha + 0.5f);
    int g = (int)(g0 + (g1 - g0) * alpha + 0.5f);
    int b = (int)(b0 + (b1 - b0) * alpha + 0.5f);

    return (uint16_t)(((r & 0x1F) << 11) | ((g & 0x3F) << 5) | (b & 0x1F));
}

// 保留相容函式簽名，方便既有 ui_cards.h 呼叫
inline void drawResetGreetingLineInCard(int lineIdx, int x, int y, int w, int h,
                                        uint16_t textColor, uint8_t textSize = 2)
{
    (void)lineIdx;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)textColor;
    (void)textSize;
}

static inline void drawGreetingPageLines(const char *const *lines, int lineCount,
                                         const unsigned long *starts,
                                         unsigned long exitStart,
                                         unsigned long elapsed,
                                         int cardX, int cardY, int cardSize,
                                         uint16_t fillCol, uint16_t textBlack)
{
    const uint8_t textSize = 2;
    const int charW = 6 * (int)textSize; // 12px
    const int charH = 8 * (int)textSize; // 16px
    const int gapY = 10;
    const int totalTextH = lineCount * charH + (lineCount - 1) * gapY;
    const int baseY = cardY + (cardSize - totalTextH) / 2;

    float exitAlpha = 1.0f;
    int exitDy = 0;
    if (elapsed >= exitStart)
    {
        float et = clamp01((float)(elapsed - exitStart) / (float)GREETING_MOVE_MS);
        float easeIn = et * et;
        exitAlpha = 1.0f - easeIn;
        exitDy = -(int)(18.0f * easeIn + 0.5f);
    }

    canvas.setTextSize(textSize);
    for (int i = 0; i < lineCount; i++)
    {
        if (elapsed < starts[i])
            continue;

        float inT = clamp01((float)(elapsed - starts[i]) / (float)GREETING_MOVE_MS);
        float inv = 1.0f - inT;
        float easeOut = 1.0f - inv * inv;
        int enterDy = (int)(-16.0f * (1.0f - easeOut));

        float alpha = min(easeOut, exitAlpha);
        if (alpha <= 0.02f)
            continue;

        const char *txt = lines[i];
        int textW = (int)strlen(txt) * charW;
        int drawX = cardX + (cardSize - textW) / 2;
        int drawY = baseY + i * (charH + gapY) + enterDy + exitDy;

        canvas.setTextColor(blend565(fillCol, textBlack, alpha));
        canvas.setCursor(drawX, drawY);
        canvas.print(txt);
    }
}
inline void renderResetGreetingCardsPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    // 置中正方形 Card（比照 Item Card 視覺風格）
    const int cardSize = 204;
    const int cardX = (240 - cardSize) / 2; // 18
    const int cardY = (280 - cardSize) / 2; // 38
    const int radius = 14;
    const int shadowDy = 3;

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t fillCol = tft.color565(248, 250, 252);
    uint16_t borderCol = tft.color565(135, 178, 220);
    uint16_t textBlack = TFT_BLACK;

    canvas.fillRoundRect(cardX, cardY + shadowDy, cardSize, cardSize, radius, shadowCol);
    canvas.fillRoundRect(cardX, cardY, cardSize, cardSize, radius, fillCol);
    canvas.drawRoundRect(cardX, cardY, cardSize, cardSize, radius, borderCol);

    unsigned long now = millis();
    if (!resetGreetingAnimActive)
    {
        startPostSelectGreetingAnim(now);
    }
    unsigned long elapsed = (now >= resetGreetingStartMs) ? (now - resetGreetingStartMs) : 0;

    if (elapsed >= RESET_ANIM_DURATION_MS)
    {
        resetGreetingAnimActive = false;
        return;
    }

    const int padX = 8;
    const int padY = 10;

    canvas.setClipRect(cardX + padX, cardY + padY, cardSize - padX * 2, cardSize - padY * 2);
    canvas.setTextWrap(false);

    if (elapsed < P2_LINE0_START)
    {
        const unsigned long p1Starts[3] = {P1_LINE0_START, P1_LINE1_START, P1_LINE2_START};
        drawGreetingPageLines(RESET_PAGE1_LINES, RESET_PAGE1_LINE_COUNT, p1Starts,
                              P1_EXIT_START, elapsed, cardX, cardY, cardSize,
                              fillCol, textBlack);
    }
    else
    {
        const unsigned long p2Starts[3] = {P2_LINE0_START, P2_LINE1_START, P2_LINE2_START};
        drawGreetingPageLines(RESET_PAGE2_LINES, RESET_PAGE2_LINE_COUNT, p2Starts,
                              P2_EXIT_START, elapsed, cardX, cardY, cardSize,
                              fillCol, textBlack);
    }

    canvas.clearClipRect();
    canvas.setTextSize(1);
}