#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include <stdio.h>
#include "sprites.h"
#include "bg_menu.h"
#include "evolution.h"

#ifndef TEST_ITEM_ID
#define TEST_ITEM_ID 10
#endif

extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern unsigned long actionEndTime;
extern unsigned long lastAnimTime;
extern int animFrame;
extern String currentAction;
extern void savePet();
extern void markMainScreenDirty();

enum ShakeGamePhase
{
    SHAKE_PHASE_START = 0,
    SHAKE_PHASE_PLAYING = 1,
    SHAKE_PHASE_FINISHED = 2
};

enum SweetZoneStatus
{
    SWEET_ZONE_LOW = -1,
    SWEET_ZONE_HIT = 0,
    SWEET_ZONE_HIGH = 1
};

struct ShakeProteinState
{
    bool active = false;
    ShakeGamePhase phase = SHAKE_PHASE_START;
    unsigned long startMs = 0;
    unsigned long endMs = 0;
    unsigned long lastTickMs = 0;
    unsigned long lastShakeMs = 0;
    int shakeCount = 0;
    int combo = 0;
    int maxCombo = 0;
    int spillCount = 0;
    float agitation = 0.0f;    // 目前搖晃強度 (0 ~ 100)
    float sweetCenter = 55.0f; // 甜蜜區中心 (0 ~ 100)
    float sweetHalfW = 16.0f;  // 甜蜜區半寬（隨杯數縮小）
    float cupProgress = 0.0f;  // 當前這杯完成度 (0 ~ 100)
    int completedShakes = 0;   // 已完成杯數
    int earnedCoins = 0;
    bool wonTestItem = false;
    bool coinsAwarded = false;
    SweetZoneStatus zoneStatus = SWEET_ZONE_LOW;
};

static ShakeProteinState shakeGame;

static const unsigned long SHAKE_GAME_DURATION_MS = 10000UL; // 10 秒限時
static const unsigned long SHAKE_RAPID_TAP_MS = 105UL;       // 連點小於 105ms 視為暴衝起泡
static const int TEST_ITEM_MIN_CUPS = 4;                     // 單局完成 >= 4 杯解鎖紅色 TEST

inline void enterShakeProteinStartPage()
{
    shakeGame.active = true;
    shakeGame.phase = SHAKE_PHASE_START;
    shakeGame.startMs = 0;
    shakeGame.endMs = 0;
    shakeGame.lastTickMs = 0;
    shakeGame.lastShakeMs = 0;
    shakeGame.shakeCount = 0;
    shakeGame.combo = 0;
    shakeGame.maxCombo = 0;
    shakeGame.spillCount = 0;
    shakeGame.agitation = 0.0f;
    shakeGame.sweetCenter = 55.0f;
    shakeGame.sweetHalfW = 16.0f;
    shakeGame.cupProgress = 0.0f;
    shakeGame.completedShakes = 0;
    shakeGame.earnedCoins = 0;
    shakeGame.wonTestItem = false;
    shakeGame.coinsAwarded = false;
    shakeGame.zoneStatus = SWEET_ZONE_LOW;
}

inline void startShakeProteinGame(unsigned long nowMs)
{
    shakeGame.active = true;
    shakeGame.phase = SHAKE_PHASE_PLAYING;
    shakeGame.startMs = nowMs;
    shakeGame.endMs = nowMs + SHAKE_GAME_DURATION_MS;
    shakeGame.lastTickMs = nowMs;
    shakeGame.lastShakeMs = 0;
    shakeGame.shakeCount = 0;
    shakeGame.combo = 0;
    shakeGame.maxCombo = 0;
    shakeGame.spillCount = 0;
    shakeGame.agitation = 22.0f;
    shakeGame.sweetCenter = 55.0f;
    shakeGame.sweetHalfW = 16.0f;
    shakeGame.cupProgress = 0.0f;
    shakeGame.completedShakes = 0;
    shakeGame.earnedCoins = 0;
    shakeGame.wonTestItem = false;
    shakeGame.coinsAwarded = false;
    shakeGame.zoneStatus = SWEET_ZONE_LOW;
}

static bool grantTestItemIfEligible()
{
    if (shakeGame.completedShakes < TEST_ITEM_MIN_CUPS)
        return false;

    if (myPet.testQty < 99)
    {
        myPet.testQty++;
    }
    return true;
}

inline bool consumeAndUseTestItem()
{
    if (myPet.testQty <= 0)
        return false;

    myPet.testQty--;
    myPet.hunger = min(100, myPet.hunger + 30);
    myPet.happiness = min(100, myPet.happiness + 25);
    myPet.fatigue = max(0, myPet.fatigue - 20);
    currentAction = "EAT";
    actionEndTime = millis() + 2800;
    lastAnimTime = millis();
    animFrame = 0;
    savePet();
    markMainScreenDirty();
    return true;
}

inline void finishShakeProteinGame()
{
    if (shakeGame.phase == SHAKE_PHASE_FINISHED)
        return;

    shakeGame.phase = SHAKE_PHASE_FINISHED;
    if (!shakeGame.coinsAwarded)
    {
        shakeGame.coinsAwarded = true;
        int bonusFromPartial = ((int)shakeGame.cupProgress * 20) / 100;
        shakeGame.earnedCoins = shakeGame.completedShakes * 95 + shakeGame.maxCombo * 8 + bonusFromPartial;
        if (shakeGame.earnedCoins <= 0 && shakeGame.shakeCount > 0)
        {
            shakeGame.earnedCoins = 15;
        }

        shakeGame.wonTestItem = grantTestItemIfEligible();
        myPet.coins += shakeGame.earnedCoins;
        myPet.fatigue = min(100, myPet.fatigue + 6);
        savePet();
        markMainScreenDirty();
    }
}

inline void updateShakeProteinGame(unsigned long nowMs)
{
    if (!shakeGame.active || shakeGame.phase != SHAKE_PHASE_PLAYING)
        return;

    if (nowMs >= shakeGame.endMs)
    {
        finishShakeProteinGame();
        return;
    }

    if (shakeGame.lastTickMs == 0)
        shakeGame.lastTickMs = nowMs;

    float dt = (nowMs - shakeGame.lastTickMs) / 1000.0f;
    if (dt > 0.1f)
        dt = 0.1f;
    shakeGame.lastTickMs = nowMs;

    float targetHalfW = max(7.5f, 16.5f - shakeGame.completedShakes * 2.2f);
    shakeGame.sweetHalfW += (targetHalfW - shakeGame.sweetHalfW) * min(1.0f, dt * 5.0f);

    float elapsedSec = (nowMs - shakeGame.startMs) / 1000.0f;
    float driftAmp = min(22.0f, 6.0f + shakeGame.completedShakes * 4.5f);
    float driftFreq = 1.3f + shakeGame.completedShakes * 0.45f;
    shakeGame.sweetCenter = 55.0f + sinf(elapsedSec * driftFreq) * driftAmp;
    shakeGame.sweetCenter = constrain(shakeGame.sweetCenter,
                                      shakeGame.sweetHalfW + 10.0f,
                                      90.0f - shakeGame.sweetHalfW);

    float decayRate = 24.0f + shakeGame.completedShakes * 3.5f;
    shakeGame.agitation = max(0.0f, shakeGame.agitation - decayRate * dt);

    float lowBound = shakeGame.sweetCenter - shakeGame.sweetHalfW;
    float highBound = shakeGame.sweetCenter + shakeGame.sweetHalfW;

    if (shakeGame.agitation > highBound)
    {
        shakeGame.zoneStatus = SWEET_ZONE_HIGH;
        shakeGame.cupProgress = max(0.0f, shakeGame.cupProgress - 26.0f * dt);
        shakeGame.combo = 0;
    }
    else if (shakeGame.agitation >= lowBound)
    {
        shakeGame.zoneStatus = SWEET_ZONE_HIT;
        float distFromCenter = fabsf(shakeGame.agitation - shakeGame.sweetCenter);
        float precisionBonus = 1.0f + max(0.0f, 1.0f - (distFromCenter / max(1.0f, shakeGame.sweetHalfW))) * 0.45f;
        float fillRate = (46.0f + shakeGame.completedShakes * 4.0f) * precisionBonus;
        shakeGame.cupProgress += fillRate * dt;

        if ((nowMs / 180) != ((nowMs - (unsigned long)(dt * 1000.0f)) / 180))
        {
            shakeGame.combo++;
            if (shakeGame.combo > shakeGame.maxCombo)
            {
                shakeGame.maxCombo = shakeGame.combo;
            }
        }

        while (shakeGame.cupProgress >= 100.0f)
        {
            shakeGame.completedShakes++;
            shakeGame.cupProgress -= 100.0f;
            shakeGame.agitation = shakeGame.sweetCenter;
        }
    }
    else
    {
        shakeGame.zoneStatus = SWEET_ZONE_LOW;
        shakeGame.cupProgress = max(0.0f, shakeGame.cupProgress - 11.0f * dt);
        if (shakeGame.combo > 0 && (nowMs - shakeGame.lastShakeMs > 320))
        {
            shakeGame.combo = max(0, shakeGame.combo - 1);
        }
    }
}

// ==========================================
// StartPage：復古乳品包裝設計 + SHAKE PROTEIN + 乳牛
// ==========================================
static void drawRetroBadgeAvatar(int cx, int cy)
{
    uint16_t retroBrown = tft.color565(112, 70, 44);
    uint16_t badgeWhite = tft.color565(252, 251, 248);

    canvas.fillCircle(cx, cy, 23, badgeWhite);
    canvas.drawCircle(cx, cy, 23, retroBrown);
    canvas.drawCircle(cx, cy, 22, retroBrown);

    canvas.fillRoundRect(cx - 9, cy - 8, 18, 17, 7, retroBrown);
    canvas.fillRoundRect(cx - 8, cy - 5, 16, 13, 6, badgeWhite);
    canvas.fillTriangle(cx - 7, cy - 6, cx + 5, cy - 7, cx - 3, cy - 1, retroBrown);
    canvas.fillCircle(cx - 4, cy - 5, 3, retroBrown);

    canvas.fillCircle(cx - 4, cy + 1, 1, retroBrown);
    canvas.fillCircle(cx + 4, cy + 1, 1, retroBrown);
    canvas.drawFastHLine(cx - 2, cy + 5, 4, retroBrown);
    canvas.drawPixel(cx - 1, cy + 6, retroBrown);
    canvas.drawPixel(cx + 2, cy + 6, retroBrown);
}

static void drawRetroMiniCow(int cx, int cy)
{
    uint16_t cowWhite = tft.color565(250, 249, 246);
    uint16_t cowBrown = tft.color565(114, 72, 46);
    uint16_t nosePink = tft.color565(238, 176, 184);
    uint16_t shadowSoft = tft.color565(142, 182, 212);

    canvas.fillEllipse(cx, cy + 15, 18, 3, shadowSoft);

    canvas.drawLine(cx + 12, cy + 2, cx + 17, cy + 7, cowWhite);
    canvas.fillCircle(cx + 17, cy + 8, 2, cowWhite);

    canvas.fillRect(cx - 9, cy + 8, 3, 6, cowWhite);
    canvas.fillRect(cx - 9, cy + 13, 3, 2, cowBrown);
    canvas.fillRect(cx - 4, cy + 8, 3, 6, cowBrown);
    canvas.fillRect(cx + 5, cy + 8, 3, 6, cowWhite);
    canvas.fillRect(cx + 5, cy + 13, 3, 2, cowBrown);
    canvas.fillRect(cx + 9, cy + 8, 3, 6, cowBrown);

    canvas.fillRoundRect(cx - 11, cy - 2, 24, 12, 4, cowWhite);
    canvas.fillRoundRect(cx - 4, cy - 2, 9, 7, 3, cowBrown);
    canvas.fillRoundRect(cx + 6, cy + 1, 7, 6, 3, cowBrown);

    canvas.fillRoundRect(cx - 17, cy - 7, 11, 12, 4, cowWhite);
    canvas.fillRect(cx - 16, cy - 9, 2, 3, cowBrown);
    canvas.fillRect(cx - 9, cy - 9, 2, 3, cowBrown);
    canvas.fillRect(cx - 19, cy - 5, 3, 3, cowBrown);
    canvas.fillRect(cx - 6, cy - 5, 3, 3, cowBrown);
    canvas.fillRect(cx - 10, cy - 7, 4, 5, cowBrown);

    canvas.fillRoundRect(cx - 17, cy + 1, 10, 5, 2, nosePink);
    canvas.drawPixel(cx - 14, cy + 3, cowBrown);
    canvas.drawPixel(cx - 10, cy + 3, cowBrown);
    canvas.drawPixel(cx - 14, cy - 3, cowBrown);
    canvas.drawPixel(cx - 9, cy - 3, cowBrown);
}

static void drawRetroBlueSubTitle(const char *txt, int cx, int y)
{
    canvas.setTextWrap(false);
    canvas.setTextSize(2);
    uint16_t blueMain = tft.color565(74, 144, 212);
    uint16_t blueShade = tft.color565(56, 114, 178);

    int len = (int)strlen(txt);
    int x0 = cx - (len * 12) / 2;

    canvas.setTextColor(blueShade);
    canvas.setCursor(x0 + 1, y + 1);
    canvas.print(txt);

    canvas.setTextColor(blueMain);
    canvas.setCursor(x0, y);
    canvas.print(txt);
    canvas.setCursor(x0 + 1, y);
    canvas.print(txt);
}

static void drawRetroBrownMainTitle(const char *txt, int cx, int y)
{
    canvas.setTextWrap(false);
    canvas.setTextSize(3);
    uint16_t brownMain = tft.color565(114, 72, 46);
    uint16_t brownBevel = tft.color565(84, 50, 30);

    int len = (int)strlen(txt);
    int totalW = len * 18;
    int x0 = cx - totalW / 2;

    canvas.setTextColor(brownBevel);
    canvas.setCursor(x0 + 1, y + 2);
    canvas.print(txt);
    canvas.setCursor(x0 + 2, y + 2);
    canvas.print(txt);

    canvas.setTextColor(brownMain);
    canvas.setCursor(x0, y);
    canvas.print(txt);
    canvas.setCursor(x0 + 1, y);
    canvas.print(txt);
    canvas.setCursor(x0, y + 1);
    canvas.print(txt);
}

inline void renderShakeProteinStartPage()
{
    uint16_t skyBlue = tft.color565(168, 206, 232);
    uint16_t bandWhite = tft.color565(250, 250, 248);
    uint16_t stripeBlueDark = tft.color565(76, 128, 196);
    uint16_t stripeBlueLight = tft.color565(118, 174, 232);

    canvas.fillScreen(skyBlue);
    const int bandTop = 76;
    const int bandH = 92;
    canvas.fillRect(0, bandTop, 240, bandH, bandWhite);

    canvas.drawFastHLine(0, bandTop - 7, 240, stripeBlueDark);
    canvas.drawFastHLine(0, bandTop - 6, 240, stripeBlueDark);
    canvas.drawFastHLine(0, bandTop - 3, 240, stripeBlueLight);
    canvas.drawFastHLine(0, bandTop - 2, 240, stripeBlueLight);

    int bandBot = bandTop + bandH;
    canvas.drawFastHLine(0, bandBot + 2, 240, stripeBlueLight);
    canvas.drawFastHLine(0, bandBot + 3, 240, stripeBlueLight);
    canvas.drawFastHLine(0, bandBot + 6, 240, stripeBlueDark);
    canvas.drawFastHLine(0, bandBot + 7, 240, stripeBlueDark);

    drawRetroBadgeAvatar(120, 50);
    drawRetroBlueSubTitle("SHAKE", 120, bandTop + 14);
    drawRetroBrownMainTitle("PROTEIN", 120, bandTop + 42);
    drawRetroMiniCow(120, bandBot + 24);

    canvas.fillRoundRect(18, 224, 94, 38, 10, tft.color565(140, 45, 55));
    canvas.drawRoundRect(18, 224, 94, 38, 10, TFT_WHITE);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(41, 235);
    canvas.print("BACK");

    canvas.fillRoundRect(128, 224, 94, 38, 10, tft.color565(36, 138, 86));
    canvas.drawRoundRect(128, 224, 94, 38, 10, TFT_WHITE);
    canvas.setCursor(145, 235);
    canvas.print("START");
}

// ==========================================
// 動態背景：紫暮像素城市 + 大樓逐個爆炸（Fight Club 結局風格）
// ==========================================
struct CityTowerSpec
{
    int x;
    int w;
    int topY;
    int baseY;
    uint16_t bodyCol;
    uint16_t shadeCol;
    bool hasAntenna;
};
static void drawPixelExplosionBurst(int cx, int cy, float phase01, uint8_t seed, bool frontLayer)
{
    uint16_t coreWhite = tft.color565(255, 250, 224);
    uint16_t flameYellow = tft.color565(255, 202, 48);
    uint16_t flameOrange = frontLayer ? tft.color565(252, 92, 28) : tft.color565(214, 76, 36);
    uint16_t smokeGray = frontLayer ? tft.color565(88, 80, 108) : tft.color565(64, 58, 84);

    float env = sinf(phase01 * 3.1415926f);
    int baseR = frontLayer ? 5 : 4;
    int ampR = frontLayer ? 18.0f : 13.0f;
    int r = baseR + (int)(env * ampR);

    // 前後煙霧團
    canvas.fillCircle(cx - r / 2, cy - r / 3, max(3, r / 2 + 2), smokeGray);
    canvas.fillCircle(cx + r / 2, cy - r / 4, max(3, r / 2 + 1), smokeGray);
    canvas.fillCircle(cx, cy - r / 2, max(4, r / 2 + 3), smokeGray);

    // 火球外焰、中焰與核心
    canvas.fillCircle(cx, cy, r, flameOrange);
    if (r > 5)
    {
        canvas.fillCircle(cx, cy, (r * 2) / 3, flameYellow);
    }
    if (r > 8 && frontLayer)
    {
        canvas.fillCircle(cx, cy, r / 3, coreWhite);
    }

    // 飛散像素火花／碎塊
    int sparks = frontLayer ? 8 : 5;
    for (int i = 0; i < sparks; i++)
    {
        float ang = (i * 0.785f) + seed * 0.7f + phase01 * 1.9f;
        int dist = 4 + (int)(phase01 * (frontLayer ? 22.0f : 15.0f)) + ((i + seed) % 3) * 3;
        int sx = cx + (int)(cosf(ang) * dist);
        int sy = cy + (int)(sinf(ang) * dist) - (int)(phase01 * 7.0f);
        uint16_t spCol = (i % 2 == 0) ? flameYellow : flameOrange;
        canvas.fillRect(sx - 2, sy - 2, frontLayer ? 4 : 3, frontLayer ? 4 : 3, spCol);
    }
}

static void drawCollapsedRubble(int x, int w, int baseY, int tiltDir, uint16_t colDark, uint16_t colMid)
{
    int rubbleH = 12;
    canvas.fillRect(x, baseY - rubbleH, w, rubbleH, colDark);

    for (int px = x; px < x + w - 3; px += 4)
    {
        int hVar = 4 + ((px * 3 + tiltDir * 5) % 9);
        canvas.fillRect(px, baseY - hVar, 4, hVar, (px / 4) % 2 == 0 ? colMid : colDark);
    }

    int leanX = (tiltDir >= 0) ? (x + w - 10) : (x + 2);
    for (int step = 0; step < 3; step++)
    {
        int sx = leanX + tiltDir * step * 3;
        int sy = baseY - 12 + step * 3;
        canvas.fillRect(sx, sy, 8, 5, colMid);
    }
}

static void drawFightClubCityBackdrop(unsigned long nowMs, float elapsedSec, float durationSec)
{
    uint16_t skyTop = tft.color565(132, 114, 174);
    uint16_t skyMid = tft.color565(154, 136, 192);
    uint16_t skyLow = tft.color565(174, 158, 206);
    uint16_t cloudLight = tft.color565(198, 206, 224);
    uint16_t cloudMid = tft.color565(134, 144, 172);
    uint16_t cloudDark = tft.color565(88, 96, 128);
    uint16_t winLit = tft.color565(166, 196, 242);
    uint16_t ruinedDark = tft.color565(34, 26, 48);
    uint16_t ruinedMid = tft.color565(56, 44, 74);
    uint16_t groundDark = tft.color565(28, 22, 42);

    canvas.fillRect(0, 0, 240, 96, skyTop);
    canvas.fillRect(0, 96, 240, 84, skyMid);
    canvas.fillRect(0, 180, 240, 100, skyLow);

    auto drawPixelCloud = [&](int cx, int cy, int w, int h)
    {
        canvas.fillRect(cx - w / 2, cy - h / 2, w, h, cloudMid);
        canvas.fillRect(cx - w / 2 + 4, cy - h / 2 - 3, w - 8, 4, cloudLight);
        canvas.fillRect(cx - w / 2 + 2, cy + h / 2 - 2, w - 4, 3, cloudDark);
    };
    int driftX = (int)((nowMs / 180) % 24) - 12;
    drawPixelCloud(74 + driftX, 58, 54, 12);
    drawPixelCloud(176 - driftX / 2, 46, 30, 10);
    drawPixelCloud(216 + driftX / 3, 86, 36, 10);

    // 後排高樓層與前排低樓層交錯配置，營造前後景層次
    static const CityTowerSpec TOWERS[6] = {
        {0, 44, 102, 258, tft.color565(64, 54, 114), tft.color565(46, 38, 88), false},    // 後排左
        {38, 42, 146, 258, tft.color565(82, 72, 136), tft.color565(60, 52, 108), false},  // 前排左
        {78, 46, 92, 258, tft.color565(50, 42, 96), tft.color565(34, 28, 72), true},      // 後排中左
        {122, 42, 138, 258, tft.color565(76, 66, 128), tft.color565(54, 46, 100), false}, // 前排中右
        {162, 46, 106, 258, tft.color565(38, 32, 76), tft.color565(26, 22, 56), true},    // 後排右
        {202, 38, 126, 258, tft.color565(68, 58, 120), tft.color565(48, 40, 92), false}}; // 前排最右

    const int numTowers = 6;
    float safeDur = max(1.0f, durationSec);
    float slotDur = safeDur / (float)numTowers;
    float clampedElapsed = constrain(elapsedSec, 0.0f, safeDur);

    // 1. 先畫後排大樓與後景爆炸
    for (int i = 0; i < numTowers; i++)
    {
        if ((i % 2) != 0)
            continue; // 偶數索引視為後排

        float startT = i * slotDur;
        float endT = (i + 1) * slotDur;
        float progress = (clampedElapsed >= endT) ? 1.0f : ((clampedElapsed > startT) ? (clampedElapsed - startT) / max(0.05f, slotDur) : 0.0f);

        bool started = (progress > 0.0f);
        bool collapsed = (progress >= 0.85f);
        int fullH = TOWERS[i].baseY - TOWERS[i].topY;
        int maxDropH = max(0, fullH - 12);
        float fallT = constrain((progress - 0.10f) / 0.75f, 0.0f, 1.0f);
        int curTop = TOWERS[i].topY + (int)(fallT * fallT * maxDropH);

        if (collapsed)
        {
            drawCollapsedRubble(TOWERS[i].x, TOWERS[i].w, TOWERS[i].baseY, (i % 2 == 0) ? 1 : -1, ruinedDark, ruinedMid);
        }
        else
        {
            uint16_t bCol = started ? ruinedMid : TOWERS[i].bodyCol;
            uint16_t sCol = started ? ruinedDark : TOWERS[i].shadeCol;
            int swayX = started ? (int)(sinf(fallT * 1.57f) * 4.0f) : 0;
            canvas.fillRect(TOWERS[i].x + swayX, curTop, TOWERS[i].w, TOWERS[i].baseY - curTop, bCol);
            canvas.fillRect(TOWERS[i].x + swayX + (TOWERS[i].w * 2) / 3, curTop, TOWERS[i].w / 3, TOWERS[i].baseY - curTop, sCol);

            if (!started && TOWERS[i].hasAntenna)
            {
                int ax = TOWERS[i].x + TOWERS[i].w / 2;
                canvas.drawFastVLine(ax, curTop - 12, 12, bCol);
                canvas.fillRect(ax - 1, curTop - 14, 3, 3, tft.color565(245, 208, 72));
            }
            if (!started)
            {
                for (int wy = curTop + 12; wy < TOWERS[i].baseY - 14; wy += 16)
                {
                    for (int wx = TOWERS[i].x + 8; wx < TOWERS[i].x + TOWERS[i].w - 10; wx += 12)
                    {
                        if (((wx + wy + i) % 3) != 0)
                            canvas.fillRect(wx, wy, 4, 7, winLit);
                    }
                }
            }
        }

        // 後景持續連環爆點（每隔一段時間或引爆期間都有火光）
        float backPulse = fmodf(elapsedSec * 2.4f + i * 0.65f, 1.0f);
        if (started || backPulse < 0.45f)
        {
            float p01 = started ? fmodf(progress * 1.6f, 1.0f) : (backPulse / 0.45f);
            int bx = TOWERS[i].x + TOWERS[i].w / 2 + (int)(sinf(elapsedSec * 5.0f + i) * 6.0f);
            int by = curTop + 6 + (int)(p01 * 14.0f);
            drawPixelExplosionBurst(bx, by, p01, (uint8_t)(i + 1), false);
        }
    }

    // 2. 再畫前排大樓與前景連環爆炸
    for (int i = 0; i < numTowers; i++)
    {
        if ((i % 2) == 0)
            continue; // 奇數索引視為前排

        float startT = i * slotDur;
        float endT = (i + 1) * slotDur;
        float progress = (clampedElapsed >= endT) ? 1.0f : ((clampedElapsed > startT) ? (clampedElapsed - startT) / max(0.05f, slotDur) : 0.0f);

        bool started = (progress > 0.0f);
        bool collapsed = (progress >= 0.85f);
        int fullH = TOWERS[i].baseY - TOWERS[i].topY;
        int maxDropH = max(0, fullH - 12);
        float fallT = constrain((progress - 0.10f) / 0.75f, 0.0f, 1.0f);
        int curTop = TOWERS[i].topY + (int)(fallT * fallT * maxDropH);

        if (collapsed)
        {
            drawCollapsedRubble(TOWERS[i].x, TOWERS[i].w, TOWERS[i].baseY, (i % 2 == 0) ? 1 : -1, ruinedDark, ruinedMid);
        }
        else
        {
            uint16_t bCol = started ? ruinedMid : TOWERS[i].bodyCol;
            uint16_t sCol = started ? ruinedDark : TOWERS[i].shadeCol;
            int swayX = started ? (int)(sinf(fallT * 1.57f) * -5.0f) : 0;
            canvas.fillRect(TOWERS[i].x + swayX, curTop, TOWERS[i].w, TOWERS[i].baseY - curTop, bCol);
            canvas.fillRect(TOWERS[i].x + swayX + (TOWERS[i].w * 2) / 3, curTop, TOWERS[i].w / 3, TOWERS[i].baseY - curTop, sCol);

            if (!started)
            {
                for (int wy = curTop + 12; wy < TOWERS[i].baseY - 14; wy += 16)
                {
                    for (int wx = TOWERS[i].x + 8; wx < TOWERS[i].x + TOWERS[i].w - 10; wx += 12)
                    {
                        if (((wx + wy + i) % 3) != 0)
                            canvas.fillRect(wx, wy, 4, 7, winLit);
                    }
                }
            }
        }

        // 前景密集連環爆（每棟在自己的時段前後都有多波爆炸，整局不斷爆）
        float frontPulse = fmodf(elapsedSec * 3.1f + i * 0.42f, 1.0f);
        if (started || frontPulse < 0.55f)
        {
            float p01 = started ? fmodf(progress * 2.1f, 1.0f) : (frontPulse / 0.55f);
            int fx = TOWERS[i].x + TOWERS[i].w / 2 + (int)(cosf(elapsedSec * 6.2f + i * 1.3f) * 7.0f);
            int fy = min(246, curTop + 12 + (int)(p01 * 22.0f));
            drawPixelExplosionBurst(fx, fy, p01, (uint8_t)(i + 7), true);
        }
    }

    canvas.fillRect(0, 256, 240, 24, groundDark);
}

// ==========================================
// 左上角綠色 Punk Style 倒數計時器（含上方 Padding）
// ==========================================
static void drawPunkGreenCountdown(int x, int y, int remainSec)
{
    uint16_t punkNeonGreen = tft.color565(72, 255, 118);
    uint16_t punkMidGreen = tft.color565(24, 178, 74);
    uint16_t punkDarkShadow = tft.color565(12, 20, 28);
    uint16_t punkAlertRed = tft.color565(255, 72, 92);

    uint16_t mainCol = (remainSec <= 3) ? punkAlertRed : punkNeonGreen;

    canvas.setTextWrap(false);
    canvas.setTextSize(2);

    canvas.setTextColor(punkDarkShadow);
    canvas.setCursor(x + 2, y + 2);
    canvas.printf("%02ds", remainSec);
    canvas.setCursor(x + 1, y + 2);
    canvas.printf("%02ds", remainSec);

    canvas.setTextColor(punkMidGreen);
    canvas.setCursor(x - 1, y + 1);
    canvas.printf("%02ds", remainSec);

    canvas.setTextColor(mainCol);
    canvas.setCursor(x, y);
    canvas.printf("%02ds", remainSec);

    for (int i = 0; i < 4; i++)
    {
        int sx = x + i * 11;
        int sy = y + 18;
        canvas.drawLine(sx, sy + 2, sx + 6, sy - 1, punkNeonGreen);
        canvas.drawLine(sx + 1, sy + 2, sx + 7, sy - 1, punkMidGreen);
    }
}

// ==========================================
// 右上角像素膠囊進度條（Max = 獲得紅色 TEST 所需總進度）
// ==========================================
static void drawTestGoalCapsuleOverlay(int rightX, int topY, int totalProgressUnits, int maxProgressUnits)
{
    const int px = 2;
    const int boltW = 7 * px;
    const int boltH = 9 * px;
    const int gap = 5;
    const int barW = 104;
    const int barH = 14;

    int totalW = boltW + gap + barW;
    int bx = rightX - totalW;
    int by = topY;

    static const uint8_t BOLT_7X9[9][7] = {
        {0, 0, 0, 0, 1, 1, 0},
        {0, 0, 0, 1, 1, 1, 0},
        {0, 0, 1, 1, 1, 0, 0},
        {0, 1, 1, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 0, 0},
        {0, 0, 1, 1, 1, 0, 0},
        {0, 1, 1, 1, 0, 0, 0},
        {0, 1, 1, 0, 0, 0, 0},
        {1, 1, 0, 0, 0, 0, 0}};

    uint16_t boltOutline = tft.color565(92, 56, 8);
    uint16_t boltGold = tft.color565(250, 196, 38);
    uint16_t boltHi = tft.color565(255, 238, 130);

    int boltTopY = by + (barH - boltH) / 2;
    for (int r = 0; r < 9; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            if (!BOLT_7X9[r][c])
                continue;
            int x0 = bx + c * px;
            int y0 = boltTopY + r * px;
            canvas.fillRect(x0 - 1, y0, px + 2, px + 2, boltOutline);
        }
    }
    for (int r = 0; r < 9; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            if (!BOLT_7X9[r][c])
                continue;
            int x0 = bx + c * px;
            int y0 = boltTopY + r * px;
            uint16_t col = (c <= 2 || r <= 2) ? boltHi : boltGold;
            canvas.fillRect(x0, y0, px, px, col);
        }
    }

    int barX = bx + boltW + gap;
    int barY = by;
    int rad = barH / 2;
    bool unlocked = (totalProgressUnits >= maxProgressUnits);

    uint16_t trackDark = tft.color565(24, 30, 42);
    uint16_t trackBorder = tft.color565(150, 162, 182);
    uint16_t fillMain = unlocked ? tft.color565(224, 56, 68) : tft.color565(248, 194, 36);
    uint16_t fillGloss = unlocked ? tft.color565(255, 175, 185) : tft.color565(255, 240, 155);

    canvas.fillRoundRect(barX, barY, barW, barH, rad, trackDark);
    canvas.drawRoundRect(barX, barY, barW, barH, rad, trackBorder);

    int clampedUnits = constrain(totalProgressUnits, 0, maxProgressUnits);
    int innerW = barW - 4;
    int fillW = (clampedUnits > 0) ? max(rad * 2, (innerW * clampedUnits) / max(1, maxProgressUnits)) : 0;
    fillW = min(innerW, fillW);

    if (fillW > 0)
    {
        int fy = barY + 2;
        int fh = barH - 4;
        int fRad = min(fh / 2, fillW / 2);
        canvas.fillRoundRect(barX + 2, fy, fillW, fh, max(1, fRad), fillMain);
        if (fillW > 8)
        {
            canvas.drawFastHLine(barX + fRad + 1, fy + 2, max(2, fillW - fRad * 2 - 2), fillGloss);
            canvas.fillRect(barX + fillW - 3, fy + 4, 2, max(2, fh - 8), fillGloss);
        }
    }

    char goalBuf[20];
    snprintf(goalBuf, sizeof(goalBuf), "TEST %d/%d", shakeGame.completedShakes, TEST_ITEM_MIN_CUPS);
    canvas.setTextSize(1);
    canvas.setTextColor(unlocked ? tft.color565(255, 130, 140) : TFT_WHITE);
    int txtW = (int)strlen(goalBuf) * 6;
    canvas.setCursor(barX + barW - txtW, barY + barH + 3);
    canvas.print(goalBuf);
}

// ==========================================
// Pixel Art Sweet Spot Bar
// ==========================================
static void drawPixelSweetSpotBar(int x, int y, int w, int h,
                                  float agitation, float sweetCenter, float sweetHalfW,
                                  SweetZoneStatus status)
{
    uint16_t pxBorder = tft.color565(24, 30, 44);
    uint16_t pxTrack = tft.color565(42, 52, 72);
    uint16_t pxGreen = tft.color565(64, 204, 124);
    uint16_t pxGreenHi = tft.color565(156, 246, 192);
    uint16_t pxPtr = (status == SWEET_ZONE_HIGH) ? tft.color565(245, 72, 82)
                                                 : ((status == SWEET_ZONE_HIT) ? TFT_WHITE : tft.color565(250, 212, 68));

    canvas.fillRect(x + 2, y - 2, w - 4, 2, pxBorder);
    canvas.fillRect(x + 2, y + h, w - 4, 2, pxBorder);
    canvas.fillRect(x - 2, y + 2, 2, h - 4, pxBorder);
    canvas.fillRect(x + w, y + 2, 2, h - 4, pxBorder);
    canvas.fillRect(x, y, w, h, pxTrack);

    float lowPct = constrain(sweetCenter - sweetHalfW, 0.0f, 100.0f);
    float highPct = constrain(sweetCenter + sweetHalfW, 0.0f, 100.0f);
    int zLeft = x + (int)((w * lowPct) / 100.0f);
    int zRight = x + (int)((w * highPct) / 100.0f);
    zLeft = (zLeft / 2) * 2;
    zRight = max(zLeft + 6, (zRight / 2) * 2);
    zRight = min(x + w - 2, zRight);

    canvas.fillRect(zLeft, y + 2, zRight - zLeft, h - 4, pxGreen);
    canvas.fillRect(zLeft, y + 2, zRight - zLeft, 3, pxGreenHi);

    for (int tx = x + 24; tx < x + w - 8; tx += 24)
    {
        canvas.drawFastVLine(tx, y + 2, h - 4, pxBorder);
    }

    int ptrX = x + (int)((w * constrain(agitation, 0.0f, 100.0f)) / 100.0f);
    ptrX = constrain(ptrX, x + 2, x + w - 3);
    canvas.fillRect(ptrX - 3, y - 4, 6, h + 8, pxBorder);
    canvas.fillRect(ptrX - 2, y - 3, 4, h + 6, pxPtr);
}

// ==========================================
// 藍色像素 Shaker（置中 + 上下移動）
// ==========================================
static void drawBluePixelShaker(int cx, int cy, int bobOffsetY, int fillPct,
                                bool isShaking, SweetZoneStatus status)
{
    int x = cx;
    int y = cy + bobOffsetY;

    uint16_t pxOutline = (status == SWEET_ZONE_HIGH) ? tft.color565(215, 58, 68)
                                                     : tft.color565(76, 108, 166);
    uint16_t tipLight = tft.color565(186, 232, 255);
    uint16_t tipMid = tft.color565(126, 198, 245);
    uint16_t collarBlue = (status == SWEET_ZONE_HIT) ? tft.color565(64, 198, 152)
                                                     : tft.color565(74, 154, 232);
    uint16_t collarHi = (status == SWEET_ZONE_HIT) ? tft.color565(165, 245, 212)
                                                   : tft.color565(152, 212, 255);
    uint16_t glassBase = tft.color565(228, 244, 255);
    uint16_t glassShade = tft.color565(178, 214, 246);
    uint16_t liquidMain = (status == SWEET_ZONE_HIGH) ? tft.color565(245, 118, 128)
                                                      : tft.color565(88, 184, 248);
    uint16_t liquidTop = (status == SWEET_ZONE_HIGH) ? tft.color565(255, 188, 192)
                                                     : tft.color565(168, 228, 255);
    uint16_t scaleCol = tft.color565(56, 128, 214);

    canvas.fillRect(x - 20, cy + 36, 40, 4, tft.color565(24, 18, 36));

    canvas.fillRect(x - 6, y - 48, 12, 4, pxOutline);
    canvas.fillRect(x - 4, y - 46, 8, 3, tipLight);
    canvas.fillRect(x - 10, y - 44, 20, 4, pxOutline);
    canvas.fillRect(x - 8, y - 42, 16, 4, tipMid);
    canvas.fillRect(x - 12, y - 38, 24, 4, pxOutline);
    canvas.fillRect(x - 10, y - 36, 20, 4, tipMid);

    canvas.fillRect(x - 20, y - 32, 40, 12, pxOutline);
    canvas.fillRect(x - 18, y - 30, 36, 8, collarBlue);
    for (int rx = x - 14; rx <= x + 12; rx += 6)
    {
        canvas.drawFastVLine(rx, y - 29, 6, collarHi);
    }

    canvas.fillRect(x - 24, y - 20, 48, 56, pxOutline);
    canvas.fillRect(x - 20, y - 18, 40, 52, glassBase);
    canvas.fillRect(x + 12, y - 18, 8, 52, glassShade);
    canvas.fillRect(x - 20, y - 18, 6, 52, TFT_WHITE);

    int clampedFill = constrain(fillPct, 0, 100);
    int innerBottom = y + 32;
    int innerH = 44;
    int fillH = (innerH * clampedFill) / 100;
    if (fillH > 0)
    {
        int fillTop = innerBottom - fillH;
        canvas.fillRect(x - 18, fillTop, 32, fillH, liquidMain);
        canvas.fillRect(x - 18, fillTop, 32, min(4, fillH), liquidTop);
    }

    canvas.drawFastVLine(x + 2, y - 10, 36, scaleCol);
    canvas.drawFastHLine(x - 4, y - 10, 6, scaleCol);
    canvas.drawFastHLine(x + 2, y - 1, 7, scaleCol);
    canvas.drawFastHLine(x - 5, y + 8, 7, scaleCol);
    canvas.drawFastHLine(x + 2, y + 17, 7, scaleCol);
    canvas.drawFastHLine(x - 6, y + 26, 8, scaleCol);

    if (isShaking)
    {
        uint16_t sparkCol = (status == SWEET_ZONE_HIGH) ? TFT_RED : tft.color565(120, 224, 255);
        canvas.fillRect(x - 28, y - 42, 4, 4, sparkCol);
        canvas.fillRect(x + 24, y - 42, 4, 4, sparkCol);
        canvas.fillRect(x - 28, y + 32, 4, 4, sparkCol);
        canvas.fillRect(x + 24, y + 32, 4, 4, sparkCol);
    }
}

// ==========================================
// EndingPage：白底圓邊＋藍色 Shadow 結算卡 + 紅色 TEST 禮物卡
// ==========================================
inline void renderShakeProteinEndingPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    const int cardX = 20;
    const int cardY = shakeGame.wonTestItem ? 22 : 38;
    const int cardW = 200;
    const int cardH = shakeGame.wonTestItem ? 132 : 164;

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t cardBg = tft.color565(248, 250, 252);
    uint16_t innerBorder = tft.color565(135, 178, 220);
    uint16_t textDark = tft.color565(18, 28, 48);
    uint16_t labelBlue = tft.color565(48, 92, 168);
    uint16_t coinCol = tft.color565(214, 142, 12);

    canvas.fillRoundRect(cardX, cardY + 5, cardW, cardH, 14, shadowCol);
    canvas.fillRoundRect(cardX, cardY, cardW, cardH, 14, cardBg);
    canvas.drawRoundRect(cardX + 3, cardY + 3, cardW - 6, cardH - 6, 11, innerBorder);

    char line1[24];
    char line2[24];
    char line3[24];
    snprintf(line1, sizeof(line1), "CUPS : %d", shakeGame.completedShakes);
    snprintf(line2, sizeof(line2), "COMBO : %d", shakeGame.maxCombo);
    snprintf(line3, sizeof(line3), "+$%d", shakeGame.earnedCoins);

    canvas.setTextSize(2);

    if (shakeGame.wonTestItem)
    {
        int x1 = 120 - ((int)strlen(line1) * 12) / 2;
        canvas.setTextColor(textDark);
        canvas.setCursor(x1, cardY + 14);
        canvas.print(line1);

        int x2 = 120 - ((int)strlen(line2) * 12) / 2;
        canvas.setTextColor(labelBlue);
        canvas.setCursor(x2, cardY + 46);
        canvas.print(line2);

        canvas.drawFastHLine(cardX + 24, cardY + 74, cardW - 48, innerBorder);

        int x3 = 120 - ((int)strlen(line3) * 12) / 2;
        canvas.setTextColor(coinCol);
        canvas.setCursor(x3, cardY + 88);
        canvas.print(line3);

        const int giftX = 20;
        const int giftY = 164;
        const int giftW = 200;
        const int giftH = 48;

        canvas.fillRoundRect(giftX, giftY + 4, giftW, giftH, 12, shadowCol);
        canvas.fillRoundRect(giftX, giftY, giftW, giftH, 12, cardBg);
        canvas.drawRoundRect(giftX + 3, giftY + 3, giftW - 6, giftH - 6, 9, innerBorder);

        drawRedSteroidIcon8(giftX + 28, giftY + giftH / 2, 4);
        canvas.setTextSize(2);
        canvas.setTextColor(textDark);
        canvas.setCursor(giftX + 54, giftY + 16);
        canvas.print("GIFT: TEST");
    }
    else
    {
        int x1 = 120 - ((int)strlen(line1) * 12) / 2;
        canvas.setTextColor(textDark);
        canvas.setCursor(x1, cardY + 26);
        canvas.print(line1);

        int x2 = 120 - ((int)strlen(line2) * 12) / 2;
        canvas.setTextColor(labelBlue);
        canvas.setCursor(x2, cardY + 66);
        canvas.print(line2);

        canvas.drawFastHLine(cardX + 24, cardY + 100, cardW - 48, innerBorder);

        int x3 = 120 - ((int)strlen(line3) * 12) / 2;
        canvas.setTextColor(coinCol);
        canvas.setCursor(x3, cardY + 116);
        canvas.print(line3);
    }

    canvas.fillRoundRect(18, 222, 94, 38, 10, tft.color565(36, 138, 86));
    canvas.drawRoundRect(18, 222, 94, 38, 10, TFT_WHITE);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(35, 233);
    canvas.print("AGAIN");

    canvas.fillRoundRect(128, 222, 94, 38, 10, tft.color565(140, 45, 55));
    canvas.drawRoundRect(128, 222, 94, 38, 10, TFT_WHITE);
    canvas.setCursor(151, 233);
    canvas.print("EXIT");
}

inline void renderShakeProteinPage()
{
    if (shakeGame.phase == SHAKE_PHASE_START)
    {
        renderShakeProteinStartPage();
        return;
    }

    if (shakeGame.phase == SHAKE_PHASE_FINISHED)
    {
        renderShakeProteinEndingPage();
        return;
    }

    unsigned long now = millis();
    float elapsedSec = (now >= shakeGame.startMs) ? ((now - shakeGame.startMs) / 1000.0f) : 0.0f;
    float durationSec = SHAKE_GAME_DURATION_MS / 1000.0f;
    drawFightClubCityBackdrop(now, elapsedSec, durationSec);

    int remainSec = 0;
    if (now < shakeGame.endMs)
    {
        remainSec = (int)((shakeGame.endMs - now + 999UL) / 1000UL);
    }

    const int topPadX = 14;
    const int topPadY = 22;

    drawPunkGreenCountdown(topPadX, topPadY, remainSec);

    int totalUnits = shakeGame.completedShakes * 100 + (int)constrain(shakeGame.cupProgress, 0.0f, 100.0f);
    int maxUnits = TEST_ITEM_MIN_CUPS * 100;
    drawTestGoalCapsuleOverlay(240 - topPadX, topPadY, totalUnits, maxUnits);

    drawPixelSweetSpotBar(20, 86, 200, 18,
                          shakeGame.agitation,
                          shakeGame.sweetCenter,
                          shakeGame.sweetHalfW,
                          shakeGame.zoneStatus);

    bool shakingNow = (now - shakeGame.lastShakeMs < 150);
    int bobY = shakingNow ? ((shakeGame.shakeCount % 2 == 0) ? -9 : 9) : (int)(sinf(now * 0.008f) * 3.0f);
    drawBluePixelShaker(120, 192, bobY, (int)shakeGame.cupProgress, shakingNow, shakeGame.zoneStatus);
}

inline bool handleShakeProteinTouch(uint16_t tx, uint16_t ty, bool isNewPress, bool &goBack)
{
    goBack = false;
    if (!isNewPress)
        return false;

    unsigned long now = millis();

    if (shakeGame.phase == SHAKE_PHASE_START)
    {
        if (tx >= 18 && tx <= 112 && ty >= 222 && ty <= 260)
        {
            shakeGame.active = false;
            goBack = true;
            return true;
        }
        if (tx >= 128 && tx <= 222 && ty >= 222 && ty <= 260)
        {
            startShakeProteinGame(now);
            return true;
        }
        return true;
    }

    if (shakeGame.phase == SHAKE_PHASE_FINISHED)
    {
        if (tx >= 18 && tx <= 112 && ty >= 222 && ty <= 260)
        {
            startShakeProteinGame(now);
            return true;
        }
        if (tx >= 128 && tx <= 222 && ty >= 222 && ty <= 260)
        {
            shakeGame.active = false;
            goBack = true;
            return true;
        }
        return true;
    }

    if (shakeGame.phase == SHAKE_PHASE_PLAYING)
    {
        bool rapidTap = (shakeGame.lastShakeMs > 0 && (now - shakeGame.lastShakeMs < SHAKE_RAPID_TAP_MS));
        shakeGame.shakeCount++;

        float tapBoost = rapidTap ? 21.0f : (13.5f + shakeGame.completedShakes * 1.2f);
        shakeGame.agitation = min(100.0f, shakeGame.agitation + tapBoost);

        if (rapidTap && shakeGame.agitation > shakeGame.sweetCenter + shakeGame.sweetHalfW)
        {
            shakeGame.spillCount++;
            shakeGame.combo = 0;
            shakeGame.cupProgress = max(0.0f, shakeGame.cupProgress - 6.0f);
        }

        shakeGame.lastShakeMs = now;
        return true;
    }

    return false;
}