#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include <stdio.h>
#include "sprites.h"
#include "bg_menu.h"
#include "evolution.h"

extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern unsigned long actionEndTime;
extern unsigned long lastAnimTime;
extern int animFrame;
extern String currentAction;
extern void savePet();
extern void markMainScreenDirty();

enum BenchGamePhase
{
    BENCH_PHASE_START = 0,
    BENCH_PHASE_PLAYING = 1,
    BENCH_PHASE_GIFT = 2,
    BENCH_PHASE_FINISHED = 3
};

enum BenchJudgeResult
{
    BENCH_JUDGE_NONE = 0,
    BENCH_JUDGE_PERFECT = 1,
    BENCH_JUDGE_GOOD = 2,
    BENCH_JUDGE_STUCK = 3
};

struct PrBenchRushState
{
    bool active = false;
    BenchGamePhase phase = BENCH_PHASE_START;
    unsigned long startMs = 0;
    unsigned long endMs = 0;
    unsigned long giftShowUntilMs = 0;
    unsigned long finishedMs = 0;
    unsigned long lastTickMs = 0;
    unsigned long judgeShowUntilMs = 0;
    unsigned long stuckUntilMs = 0;

    float barPhase = 0.0f;          // 0.0 = 頂端 Lockout, 0.5 = 底部 Drive, 1.0 = 回到頂端 Lockout
    float barSpeed = 0.85f;         // 每秒循環圈數（隨重量提升加快）
    bool driveHitThisCycle = false; // 本輪底部發力點是否已判定
    bool lockHitThisCycle = false;  // 本輪頂部鎖定點是否已判定

    int currentWeightKg = 40; // 40 -> 50 -> 60 -> 65 -> 75 -> 85 -> 100
    int maxPrKg = 40;
    int totalReps = 0;
    int repsAtCurrentWeight = 0;
    int combo = 0;
    int maxCombo = 0;
    int earnedCoins = 0;
    bool wonHairTonic = false;
    bool coinsAwarded = false;
    BenchJudgeResult lastJudge = BENCH_JUDGE_NONE;
};

struct TonicUseAnimState
{
    bool active = false;
    unsigned long startMs = 0;
    unsigned long durationMs = 1600UL;
};

static PrBenchRushState benchGame;
static TonicUseAnimState tonicUseAnim;

static const unsigned long BENCH_GAME_DURATION_MS = 12000UL; // 12 秒限時衝刺
static const unsigned long BENCH_GIFT_CARD_MS = 2200UL;      // Gift 卡片展示時長
static const int BENCH_PR_GOAL_KG = 60;                      // 推起 >= 100kg 送藍色生髮水

static int getNextBenchWeight(int currentKg)
{
    if (currentKg < 50)
        return 50;
    if (currentKg < 60)
        return 60;
    if (currentKg < 65)
        return 65;
    if (currentKg < 75)
        return 75;
    if (currentKg < 85)
        return 85;
    if (currentKg < 100)
        return 100;
    return currentKg + 10;
}

// ==========================================
// TONIC 使用動畫
// ==========================================
inline bool isTonicUseAnimActive(unsigned long nowMs)
{
    if (!tonicUseAnim.active)
        return false;
    if (nowMs - tonicUseAnim.startMs >= tonicUseAnim.durationMs)
    {
        tonicUseAnim.active = false;
        if (currentAction == "TONIC")
        {
            currentAction = "IDLE";
        }
        markMainScreenDirty();
        return false;
    }
    return true;
}

inline void startTonicUseAnim(unsigned long nowMs)
{
    tonicUseAnim.active = true;
    tonicUseAnim.startMs = nowMs;
    tonicUseAnim.durationMs = 1600UL;
    currentAction = "TONIC";
    actionEndTime = nowMs + tonicUseAnim.durationMs;
    lastAnimTime = nowMs;
    animFrame = 0;
    markMainScreenDirty();
}

inline void updateTonicUseAnim(unsigned long nowMs)
{
    if (!tonicUseAnim.active)
        return;
    if (nowMs - tonicUseAnim.startMs >= tonicUseAnim.durationMs)
    {
        tonicUseAnim.active = false;
        if (currentAction == "TONIC")
        {
            currentAction = "IDLE";
        }
        markMainScreenDirty();
    }
}

// 藍色生髮水像素瓶圖示（cx, cy 為中心點）
static void drawBlueHairTonicIcon(int cx, int cy, int scale)
{
    int s = max(1, scale);
    uint16_t outline = tft.color565(18, 28, 48);
    uint16_t bottleBlue = tft.color565(46, 152, 245);
    uint16_t bottleLight = tft.color565(148, 216, 255);
    uint16_t bottleDark = tft.color565(24, 88, 178);
    uint16_t capSilver = tft.color565(216, 226, 238);

    // 瓶蓋
    canvas.fillRect(cx - 2 * s, cy - 6 * s, 4 * s, 2 * s, capSilver);
    canvas.drawRect(cx - 2 * s, cy - 6 * s, 4 * s, 2 * s, outline);

    // 瓶身
    canvas.fillRect(cx - 4 * s, cy - 4 * s, 8 * s, 9 * s, bottleBlue);
    canvas.fillRect(cx - 3 * s, cy - 3 * s, 2 * s, 7 * s, bottleLight);
    canvas.fillRect(cx + 2 * s, cy - 3 * s, 2 * s, 7 * s, bottleDark);
    canvas.drawRect(cx - 4 * s, cy - 4 * s, 8 * s, 9 * s, outline);

    // 標籤條
    canvas.fillRect(cx - 3 * s, cy - s, 6 * s, 3 * s, TFT_WHITE);
}

inline void drawTonicUseAnimOverlay(int petCx, int petTopY, unsigned long nowMs)
{
    if (!isTonicUseAnimActive(nowMs))
        return;

    float t = (float)(nowMs - tonicUseAnim.startMs) / (float)tonicUseAnim.durationMs;
    if (t < 0.0f)
        t = 0.0f;
    if (t > 1.0f)
        t = 1.0f;

    uint16_t auraCol = tft.color565(72, 186, 255);
    uint16_t dropCol = tft.color565(168, 232, 255);
    uint16_t sparkCol = tft.color565(255, 224, 72);

    // 頭頂光環與閃爍星點
    int ringR = 14 + (int)(sinf(t * 12.566f) * 3.0f);
    canvas.drawEllipse(petCx, petTopY - 8, ringR + 6, max(4, ringR / 3), auraCol);

    for (int i = 0; i < 4; i++)
    {
        float ang = t * 6.28318f + i * 1.57079f;
        int sx = petCx + (int)lroundf(cosf(ang) * 26.0f);
        int sy = petTopY - 10 + (int)lroundf(sinf(ang) * 9.0f);
        uint16_t sc = ((i + animFrame) % 2 == 0) ? sparkCol : dropCol;
        canvas.fillRect(sx - 2, sy, 5, 1, sc);
        canvas.fillRect(sx, sy - 2, 1, 5, sc);
    }

    // 藍色生髮水瓶傾斜滴落
    int bottleCx = petCx + 24;
    int bottleCy = petTopY - 40 + (int)lroundf(sinf(t * 9.4247f) * 2.0f);
    drawBlueHairTonicIcon(bottleCx, bottleCy, 2);

    float dropP = fmodf(t * 2.8f, 1.0f);
    int dx = bottleCx - 10 - (int)(dropP * 8.0f);
    int dy = bottleCy + 6 + (int)(dropP * 24.0f);
    canvas.fillCircle(dx, dy, 3, dropCol);

    // 頂部狀態提示條
    canvas.fillRoundRect(46, 42, 148, 22, 6, tft.color565(16, 28, 48));
    canvas.drawRoundRect(46, 42, 148, 22, 6, auraCol);
    canvas.setTextSize(1);
    canvas.setTextColor(dropCol);
    canvas.setCursor(58, 49);
    canvas.printf("TONIC USED! HAIR LV.%d", myPet.hairStage);
}

// ==========================================
// EarnSteroid 獨立 DialogCard
// ==========================================
inline void drawEarnSteroidCard(int x, int y, int w, int h, int qty)
{
    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t cardBg = tft.color565(248, 250, 252);
    uint16_t innerBorder = tft.color565(228, 92, 186);
    uint16_t textDark = tft.color565(18, 28, 48);
    uint16_t accentPink = tft.color565(196, 48, 148);

    canvas.fillRoundRect(x, y + 4, w, h, 12, shadowCol);
    canvas.fillRoundRect(x, y, w, h, 12, cardBg);
    canvas.drawRoundRect(x + 3, y + 3, w - 6, h - 6, 9, innerBorder);

    // 左側藥瓶徽章
    int iconCx = x + 28;
    int iconCy = y + h / 2;
    canvas.fillRoundRect(x + 11, y + 10, 34, h - 20, 8, tft.color565(36, 22, 48));
    canvas.fillRoundRect(iconCx - 5, iconCy - 9, 10, 18, 3, tft.color565(224, 54, 72));
    canvas.fillRect(iconCx - 3, iconCy - 4, 6, 8, tft.color565(255, 160, 170));
    canvas.fillRect(iconCx - 3, iconCy - 12, 6, 3, tft.color565(220, 226, 236));

    canvas.setTextSize(1);
    canvas.setTextColor(accentPink);
    canvas.setCursor(x + 54, y + 12);
    canvas.print("STEROID REWARD");

    canvas.setTextSize(2);
    canvas.setTextColor(textDark);
    canvas.setCursor(x + 54, y + 26);
    canvas.printf("STEROID +%d", max(1, qty));
}

// ==========================================
// 仿 Shake Protein 風格的禮物卡光效與閃爍粒子
// ==========================================
static void drawShakeStyleGiftAnim(int cx, int cy, unsigned long nowMs, float reveal01)
{
    int animPhase = (int)((nowMs / 130) % 4);
    float pulse = 0.75f + 0.25f * sinf(nowMs * 0.012f);

    uint16_t auraOuter = tft.color565(72, 186, 255);
    uint16_t auraInner = tft.color565(186, 236, 255);
    uint16_t sparkleGold = tft.color565(255, 222, 74);

    int ringR = (int)((16.0f + animPhase * 3.5f) * pulse * reveal01);
    if (ringR > 3)
    {
        canvas.drawCircle(cx, cy, ringR, auraOuter);
        if (ringR > 6)
        {
            canvas.drawCircle(cx, cy, ringR - 2, auraInner);
        }
    }

    static const int dx[6] = {-20, 20, -16, 17, 0, 12};
    static const int dy[6] = {-12, -10, 13, 12, -18, 15};
    for (int i = 0; i < 6; i++)
    {
        if (((animPhase + i) % 2) == 0)
        {
            int px = cx + (int)(dx[i] * reveal01);
            int py = cy + (int)(dy[i] * reveal01);
            uint16_t col = (i % 2 == 0) ? sparkleGold : auraInner;
            canvas.fillRect(px - 2, py - 2, 4, 4, col);
        }
    }
}

inline void enterPrBenchStartPage()
{
    benchGame.active = true;
    benchGame.phase = BENCH_PHASE_START;
    benchGame.startMs = 0;
    benchGame.endMs = 0;
    benchGame.giftShowUntilMs = 0;
    benchGame.finishedMs = 0;
    benchGame.lastTickMs = 0;
    benchGame.judgeShowUntilMs = 0;
    benchGame.stuckUntilMs = 0;
    benchGame.barPhase = 0.0f;
    benchGame.barSpeed = 0.85f;
    benchGame.driveHitThisCycle = false;
    benchGame.lockHitThisCycle = false;
    benchGame.currentWeightKg = 40;
    benchGame.maxPrKg = 40;
    benchGame.totalReps = 0;
    benchGame.repsAtCurrentWeight = 0;
    benchGame.combo = 0;
    benchGame.maxCombo = 0;
    benchGame.earnedCoins = 0;
    benchGame.wonHairTonic = false;
    benchGame.coinsAwarded = false;
    benchGame.lastJudge = BENCH_JUDGE_NONE;
}

inline void startPrBenchGame(unsigned long nowMs)
{
    benchGame.active = true;
    benchGame.phase = BENCH_PHASE_PLAYING;
    benchGame.startMs = nowMs;
    benchGame.endMs = nowMs + BENCH_GAME_DURATION_MS;
    benchGame.giftShowUntilMs = 0;
    benchGame.finishedMs = 0;
    benchGame.lastTickMs = nowMs;
    benchGame.judgeShowUntilMs = 0;
    benchGame.stuckUntilMs = 0;
    benchGame.barPhase = 0.05f;
    benchGame.barSpeed = 0.88f;
    benchGame.driveHitThisCycle = false;
    benchGame.lockHitThisCycle = false;
    benchGame.currentWeightKg = 40;
    benchGame.maxPrKg = 40;
    benchGame.totalReps = 0;
    benchGame.repsAtCurrentWeight = 0;
    benchGame.combo = 0;
    benchGame.maxCombo = 0;
    benchGame.earnedCoins = 0;
    benchGame.wonHairTonic = false;
    benchGame.coinsAwarded = false;
    benchGame.lastJudge = BENCH_JUDGE_NONE;
}

inline void enterPrBenchFinishedCard(unsigned long nowMs)
{
    benchGame.phase = BENCH_PHASE_FINISHED;
    benchGame.finishedMs = nowMs;
}

inline void finishPrBenchGame()
{
    if (benchGame.phase == BENCH_PHASE_GIFT || benchGame.phase == BENCH_PHASE_FINISHED)
        return;

    unsigned long nowMs = millis();

    if (!benchGame.coinsAwarded)
    {
        benchGame.coinsAwarded = true;
        int prBonus = max(0, (benchGame.maxPrKg - 40) * 6);
        benchGame.earnedCoins = benchGame.totalReps * 38 + benchGame.maxCombo * 12 + prBonus;
        if (benchGame.earnedCoins <= 0 && benchGame.totalReps > 0)
        {
            benchGame.earnedCoins = 20;
        }

        if (benchGame.maxPrKg >= BENCH_PR_GOAL_KG)
        {
            benchGame.wonHairTonic = true;
            if (myPet.hairTonicQty < 99)
            {
                myPet.hairTonicQty++;
            }
        }

        myPet.coins += benchGame.earnedCoins;
        myPet.fatigue = min(100, myPet.fatigue + 8);
        savePet();
        markMainScreenDirty();
    }

    // 結束遊戲時如有 Gift，先彈出 Gift 卡片再切到結算卡片
    if (benchGame.wonHairTonic)
    {
        benchGame.phase = BENCH_PHASE_GIFT;
        benchGame.giftShowUntilMs = nowMs + BENCH_GIFT_CARD_MS;
    }
    else
    {
        enterPrBenchFinishedCard(nowMs);
    }
}

inline void updatePrBenchGame(unsigned long nowMs)
{
    if (!benchGame.active)
        return;

    if (benchGame.phase == BENCH_PHASE_PLAYING)
    {
        if (nowMs >= benchGame.endMs)
        {
            finishPrBenchGame();
            return;
        }

        if (benchGame.lastTickMs == 0)
            benchGame.lastTickMs = nowMs;

        float dt = (nowMs - benchGame.lastTickMs) / 1000.0f;
        if (dt > 0.1f)
            dt = 0.1f;
        benchGame.lastTickMs = nowMs;

        if (nowMs < benchGame.stuckUntilMs)
            return;

        float prevPhase = benchGame.barPhase;
        benchGame.barPhase += benchGame.barSpeed * dt;

        if (benchGame.barPhase >= 1.0f)
        {
            benchGame.barPhase -= 1.0f;
            benchGame.driveHitThisCycle = false;
            benchGame.lockHitThisCycle = false;
        }

        if (prevPhase <= 0.64f && benchGame.barPhase > 0.64f && !benchGame.driveHitThisCycle)
        {
            benchGame.combo = 0;
            benchGame.lastJudge = BENCH_JUDGE_STUCK;
            benchGame.judgeShowUntilMs = nowMs + 420UL;
            benchGame.stuckUntilMs = nowMs + 260UL;
            benchGame.driveHitThisCycle = true;
        }
    }
    else if (benchGame.phase == BENCH_PHASE_GIFT)
    {
        if (nowMs >= benchGame.giftShowUntilMs)
        {
            enterPrBenchFinishedCard(nowMs);
        }
    }
}

// ==========================================
// StartPage：美式復古健身房紅白海報風
// ==========================================
static void drawVintageGymPosterStartPage()
{
    uint16_t posterCream = tft.color565(248, 242, 228);
    uint16_t vintageRed = tft.color565(198, 42, 46);
    uint16_t vintageRedDark = tft.color565(146, 26, 30);
    uint16_t vintageNavy = tft.color565(28, 38, 64);
    uint16_t vintageGold = tft.color565(234, 178, 46);

    canvas.fillScreen(posterCream);

    const int stripeBandH = 18;
    for (int x = -24; x < 264; x += 16)
    {
        canvas.fillTriangle(x, 0, x + 8, 0, x - 8, stripeBandH, vintageRed);
        canvas.fillTriangle(x + 8, 0, x, stripeBandH, x - 8, stripeBandH, vintageRed);
        canvas.fillTriangle(x, 266, x + 8, 266, x - 8, 280, vintageRed);
        canvas.fillTriangle(x + 8, 266, x, 280, x - 8, 280, vintageRed);
    }
    canvas.drawFastHLine(0, stripeBandH, 240, vintageNavy);
    canvas.drawFastHLine(0, stripeBandH + 2, 240, vintageRedDark);

    canvas.drawRect(8, 24, 224, 192, vintageNavy);
    canvas.drawRect(11, 27, 218, 186, vintageRed);

    const int cx = 120;
    const int cy = 62;
    canvas.fillCircle(cx, cy, 24, vintageNavy);
    canvas.fillCircle(cx, cy, 21, vintageRed);
    canvas.drawCircle(cx, cy, 17, posterCream);
    canvas.fillCircle(cx, cy, 6, vintageNavy);
    canvas.fillCircle(cx, cy, 3, posterCream);

    auto drawMiniStar = [&](int sx, int sy)
    {
        canvas.fillRect(sx - 1, sy - 4, 3, 9, vintageGold);
        canvas.fillRect(sx - 4, sy - 1, 9, 3, vintageGold);
    };
    drawMiniStar(cx - 36, cy);
    drawMiniStar(cx + 36, cy);

    canvas.setTextWrap(false);
    canvas.setTextSize(1);
    canvas.setTextColor(vintageRedDark);
    const char *estTxt = "IRON CLUB • 100KG TONIC";
    canvas.setCursor(120 - ((int)strlen(estTxt) * 6) / 2, 92);
    canvas.print(estTxt);

    canvas.setTextSize(3);
    const char *line1 = "PR BENCH";
    int x1 = 120 - ((int)strlen(line1) * 18) / 2;
    canvas.setTextColor(vintageNavy);
    canvas.setCursor(x1 + 2, 110);
    canvas.print(line1);
    canvas.setTextColor(vintageRed);
    canvas.setCursor(x1, 108);
    canvas.print(line1);
    canvas.setCursor(x1 + 1, 108);
    canvas.print(line1);

    canvas.fillRect(42, 142, 156, 30, vintageNavy);
    canvas.drawRect(44, 144, 152, 26, vintageGold);
    canvas.setTextSize(2);
    const char *line2 = "RUSH";
    int x2 = 120 - ((int)strlen(line2) * 12) / 2;
    canvas.setTextColor(posterCream);
    canvas.setCursor(x2, 149);
    canvas.print(line2);
    canvas.setCursor(x2 + 1, 149);
    canvas.print(line2);

    canvas.fillRect(58, 188, 124, 4, vintageNavy);
    canvas.fillRect(66, 180, 6, 20, vintageRed);
    canvas.fillRect(74, 182, 5, 16, vintageNavy);
    canvas.fillRect(168, 180, 6, 20, vintageRed);
    canvas.fillRect(161, 182, 5, 16, vintageNavy);

    canvas.fillRoundRect(18, 222, 94, 38, 10, vintageRedDark);
    canvas.drawRoundRect(18, 222, 94, 38, 10, vintageNavy);
    canvas.setTextSize(2);
    canvas.setTextColor(posterCream);
    canvas.setCursor(41, 233);
    canvas.print("BACK");

    canvas.fillRoundRect(128, 222, 94, 38, 10, vintageNavy);
    canvas.drawRoundRect(128, 222, 94, 38, 10, vintageGold);
    canvas.setTextColor(vintageGold);
    canvas.setCursor(145, 233);
    canvas.print("START");
}

// ==========================================
// 遊戲內背景：復古紅白力舉館 + 動態氣氛燈
// ==========================================
static void drawBenchGymArenaBackdrop(unsigned long nowMs, int weightKg, int combo)
{
    uint16_t wallDark = tft.color565(34, 30, 44);
    uint16_t wallMid = tft.color565(48, 42, 62);
    uint16_t stripeRed = tft.color565(156, 36, 42);
    uint16_t stripeCream = tft.color565(214, 204, 186);
    uint16_t floorRubber = tft.color565(26, 26, 34);
    uint16_t floorSpec = tft.color565(46, 48, 62);

    canvas.fillScreen(wallDark);

    canvas.fillRect(0, 56, 240, 128, wallMid);
    canvas.fillRect(0, 74, 240, 8, stripeRed);
    canvas.fillRect(0, 84, 240, 4, stripeCream);

    if (combo >= 3 || weightKg >= 85)
    {
        uint16_t glowCol = ((nowMs / 180) % 2 == 0) ? tft.color565(238, 178, 46) : tft.color565(72, 186, 255);
        canvas.fillCircle(32, 64, 5, glowCol);
        canvas.fillCircle(172, 64, 5, glowCol);
    }

    canvas.fillRect(0, 184, 240, 96, floorRubber);
    canvas.drawFastHLine(0, 184, 240, stripeRed);
    for (int fy = 196; fy < 280; fy += 16)
    {
        for (int fx = ((fy / 16) % 2) * 18; fx < 240; fx += 36)
        {
            canvas.fillRect(fx, fy, 4, 2, floorSpec);
        }
    }
}

// ==========================================
// 左上角綠色 Punk Style 倒數計時器（含上方 Padding）
// ==========================================
static void drawBenchPunkCountdown(int x, int y, int remainSec)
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
// 右上角像素膠囊進度條（100KG PR 達標送藍色生髮水）
// ==========================================
static void drawBenchPrCapsuleOverlay(int rightX, int topY, int currentKg, int targetKg)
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
    bool unlocked = (currentKg >= targetKg);

    uint16_t trackDark = tft.color565(24, 30, 42);
    uint16_t trackBorder = tft.color565(150, 162, 182);
    uint16_t fillMain = unlocked ? tft.color565(46, 152, 245) : tft.color565(248, 194, 36);
    uint16_t fillGloss = unlocked ? tft.color565(168, 226, 255) : tft.color565(255, 240, 155);

    canvas.fillRoundRect(barX, barY, barW, barH, rad, trackDark);
    canvas.drawRoundRect(barX, barY, barW, barH, rad, trackBorder);

    int baseKg = 35;
    int spanKg = max(1, targetKg - baseKg);
    int progKg = constrain(currentKg - baseKg, 0, spanKg);
    int innerW = barW - 4;
    int fillW = (progKg > 0) ? max(rad * 2, (innerW * progKg) / spanKg) : 0;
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

    char prBuf[22];
    snprintf(prBuf, sizeof(prBuf), "PR %d/%dKG", currentKg, targetKg);
    canvas.setTextSize(1);
    canvas.setTextColor(unlocked ? tft.color565(132, 214, 255) : TFT_WHITE);
    int txtW = (int)strlen(prBuf) * 6;
    canvas.setCursor(barX + barW - txtW, barY + barH + 3);
    canvas.print(prBuf);
}

// ==========================================
// 中央像素臥推台與動態槓鈴
// ==========================================
static void drawPixelBenchLifter(int cx, int baseY, float barPhase, int weightKg, bool isStuck, BenchJudgeResult judge)
{
    float depth01 = 1.0f - fabsf(barPhase * 2.0f - 1.0f);
    int barY = baseY - 62 + (int)(depth01 * 28.0f);
    int jitterX = isStuck ? (((millis() / 35) % 2 == 0) ? -3 : 3) : 0;

    uint16_t rackSteel = tft.color565(92, 102, 122);
    uint16_t rackDark = tft.color565(54, 60, 76);
    uint16_t benchPad = tft.color565(184, 38, 44);
    uint16_t skinTone = tft.color565(246, 206, 176);
    uint16_t shirtBlue = tft.color565(46, 118, 212);
    uint16_t barChrome = tft.color565(214, 224, 238);

    canvas.fillEllipse(cx, baseY + 6, 54, 6, tft.color565(16, 16, 22));

    canvas.fillRect(cx - 44, baseY - 78, 6, 82, rackDark);
    canvas.fillRect(cx + 38, baseY - 78, 6, 82, rackDark);
    canvas.fillRect(cx - 42, baseY - 78, 2, 82, rackSteel);
    canvas.fillRect(cx + 40, baseY - 78, 2, 82, rackSteel);

    canvas.fillRect(cx - 18, baseY - 22, 36, 8, benchPad);
    canvas.drawRect(cx - 18, baseY - 22, 36, 8, TFT_BLACK);
    canvas.fillRect(cx - 6, baseY - 14, 12, 18, rackDark);
    canvas.fillRect(cx - 22, baseY + 2, 44, 4, rackSteel);

    canvas.fillRoundRect(cx - 10, baseY - 34, 20, 14, 5, skinTone);
    canvas.fillRect(cx - 10, baseY - 36, 20, 5, tft.color565(42, 34, 32));
    canvas.fillRoundRect(cx - 18, baseY - 28, 36, 12, 4, shirtBlue);

    int armTopY = barY + 2;
    int armBotY = baseY - 26;
    canvas.fillRect(cx - 24, armTopY, 6, max(4, armBotY - armTopY), skinTone);
    canvas.fillRect(cx + 18, armTopY, 6, max(4, armBotY - armTopY), skinTone);

    int bx = cx + jitterX;
    canvas.fillRect(bx - 68, barY, 136, 4, barChrome);
    canvas.drawFastHLine(bx - 68, barY, 136, TFT_WHITE);

    uint16_t plateMain = tft.color565(48, 184, 96);
    int platePairs = 1;
    if (weightKg >= 50)
    {
        plateMain = tft.color565(242, 194, 42);
        platePairs = 2;
    }
    if (weightKg >= 65)
    {
        plateMain = tft.color565(56, 134, 228);
        platePairs = 2;
    }
    if (weightKg >= 85)
    {
        plateMain = tft.color565(218, 48, 56);
        platePairs = 3;
    }

    for (int p = 0; p < platePairs; p++)
    {
        int offset = 44 + p * 7;
        int ph = 26 - p * 3;
        int py = barY + 2 - ph / 2;
        uint16_t pCol = (p == 2) ? tft.color565(72, 186, 255) : plateMain;

        canvas.fillRect(bx - offset - 5, py, 5, ph, pCol);
        canvas.drawRect(bx - offset - 5, py, 5, ph, TFT_BLACK);

        canvas.fillRect(bx + offset, py, 5, ph, pCol);
        canvas.drawRect(bx + offset, py, 5, ph, TFT_BLACK);
    }

    if (judge == BENCH_JUDGE_PERFECT)
    {
        uint16_t sparkCol = tft.color565(255, 224, 68);
        canvas.fillRect(bx - 66, barY - 12, 4, 4, sparkCol);
        canvas.fillRect(bx + 62, barY - 12, 4, 4, sparkCol);
        canvas.fillRect(bx - 58, barY + 12, 4, 4, sparkCol);
        canvas.fillRect(bx + 54, barY + 12, 4, 4, sparkCol);
    }
}

// ==========================================
// 右側垂直節奏判定軌道
// ==========================================
static void drawVerticalRhythmTrack(int trackX, int trackY, int trackW, int trackH,
                                    float barPhase, bool driveHit, bool lockHit, bool isStuck)
{
    uint16_t borderCol = tft.color565(22, 26, 38);
    uint16_t bgCol = tft.color565(36, 42, 60);
    uint16_t lockZoneCol = lockHit ? tft.color565(88, 118, 148) : tft.color565(64, 212, 132);
    uint16_t driveZoneCol = driveHit ? tft.color565(88, 118, 148) : tft.color565(248, 194, 42);

    canvas.fillRect(trackX - 2, trackY - 2, trackW + 4, trackH + 4, borderCol);
    canvas.fillRect(trackX, trackY, trackW, trackH, bgCol);

    const int zoneH = 18;
    canvas.fillRect(trackX + 2, trackY + 2, trackW - 4, zoneH, lockZoneCol);
    canvas.drawRect(trackX + 2, trackY + 2, trackW - 4, zoneH, TFT_WHITE);

    canvas.fillRect(trackX + 2, trackY + trackH - zoneH - 2, trackW - 4, zoneH, driveZoneCol);
    canvas.drawRect(trackX + 2, trackY + trackH - zoneH - 2, trackW - 4, zoneH, TFT_WHITE);

    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(trackX - 6, trackY - 11);
    canvas.print("LOCK");
    canvas.setCursor(trackX - 8, trackY + trackH + 4);
    canvas.print("DRIVE");

    float depth01 = 1.0f - fabsf(barPhase * 2.0f - 1.0f);
    int curY = trackY + 6 + (int)(depth01 * (trackH - 12));
    uint16_t ptrCol = isStuck ? tft.color565(248, 68, 78) : TFT_WHITE;

    canvas.fillRect(trackX - 4, curY - 3, trackW + 8, 6, borderCol);
    canvas.fillRect(trackX - 3, curY - 2, trackW + 6, 4, ptrCol);
}

// ==========================================
// GiftPage：先彈出獨立 Gift 卡片，再切到結算卡片
// ==========================================
inline void renderPrBenchGiftCardPage()
{
    unsigned long now = millis();
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    unsigned long elapsed = (now > benchGame.endMs) ? (now - benchGame.endMs) : 0;
    float reveal01 = constrain(elapsed / 320.0f, 0.0f, 1.0f);

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t cardBg = tft.color565(248, 250, 252);
    uint16_t innerBorder = tft.color565(64, 166, 248);
    uint16_t textDark = tft.color565(18, 28, 48);
    uint16_t labelBlue = tft.color565(24, 98, 198);

    const int cardX = 18;
    const int cardY = 48;
    const int cardW = 204;
    const int cardH = 148;

    canvas.fillRoundRect(cardX, cardY + 5, cardW, cardH, 14, shadowCol);
    canvas.fillRoundRect(cardX, cardY, cardW, cardH, 14, cardBg);
    canvas.drawRoundRect(cardX + 3, cardY + 3, cardW - 6, cardH - 6, 11, innerBorder);

    canvas.setTextSize(1);
    canvas.setTextColor(labelBlue);
    const char *hdr = "100KG PR GIFT";
    canvas.setCursor(120 - ((int)strlen(hdr) * 6) / 2, cardY + 14);
    canvas.print(hdr);

    int iconCx = 120;
    int iconCy = cardY + 64;
    drawShakeStyleGiftAnim(iconCx, iconCy, now, reveal01);
    drawBlueHairTonicIcon(iconCx, iconCy, 3);

    canvas.setTextSize(2);
    canvas.setTextColor(textDark);
    const char *gTitle = "BLUE TONIC";
    canvas.setCursor(120 - ((int)strlen(gTitle) * 12) / 2, cardY + 102);
    canvas.print(gTitle);

    canvas.setTextSize(1);
    canvas.setTextColor(labelBlue);
    char qtyBuf[24];
    snprintf(qtyBuf, sizeof(qtyBuf), "+1 (TOTAL: %d)", myPet.hairTonicQty);
    canvas.setCursor(120 - ((int)strlen(qtyBuf) * 6) / 2, cardY + 126);
    canvas.print(qtyBuf);
}

// ==========================================
// EndingPage：結算卡片（在 Gift 卡片之後顯示）
// ==========================================
inline void renderPrBenchEndingPage()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    const int cardX = 20;
    const int cardY = 38;
    const int cardW = 200;
    const int cardH = 164;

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
    snprintf(line1, sizeof(line1), "PR : %dKG", benchGame.maxPrKg);
    snprintf(line2, sizeof(line2), "REPS : %d", benchGame.totalReps);
    snprintf(line3, sizeof(line3), "+$%d", benchGame.earnedCoins);

    canvas.setTextSize(2);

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

inline void renderPrBenchRushPage()
{
    if (benchGame.phase == BENCH_PHASE_START)
    {
        drawVintageGymPosterStartPage();
        return;
    }

    if (benchGame.phase == BENCH_PHASE_GIFT)
    {
        renderPrBenchGiftCardPage();
        return;
    }

    if (benchGame.phase == BENCH_PHASE_FINISHED)
    {
        renderPrBenchEndingPage();
        return;
    }

    unsigned long now = millis();
    drawBenchGymArenaBackdrop(now, benchGame.currentWeightKg, benchGame.combo);

    int remainSec = 0;
    if (now < benchGame.endMs)
    {
        remainSec = (int)((benchGame.endMs - now + 999UL) / 1000UL);
    }

    const int topPadX = 14;
    const int topPadY = 22;

    drawBenchPunkCountdown(topPadX, topPadY, remainSec);
    drawBenchPrCapsuleOverlay(240 - topPadX, topPadY, benchGame.maxPrKg, BENCH_PR_GOAL_KG);

    bool isStuck = (now < benchGame.stuckUntilMs);
    BenchJudgeResult activeJudge = (now < benchGame.judgeShowUntilMs) ? benchGame.lastJudge : BENCH_JUDGE_NONE;
    drawPixelBenchLifter(98, 212, benchGame.barPhase, benchGame.currentWeightKg, isStuck, activeJudge);

    drawVerticalRhythmTrack(202, 86, 18, 132,
                            benchGame.barPhase,
                            benchGame.driveHitThisCycle,
                            benchGame.lockHitThisCycle,
                            isStuck);

    if (activeJudge != BENCH_JUDGE_NONE)
    {
        const char *jTxt = (activeJudge == BENCH_JUDGE_PERFECT) ? "PERFECT!"
                                                                : ((activeJudge == BENCH_JUDGE_GOOD) ? "GOOD!" : "STUCK!");
        uint16_t jCol = (activeJudge == BENCH_JUDGE_PERFECT) ? tft.color565(255, 224, 64)
                                                             : ((activeJudge == BENCH_JUDGE_GOOD) ? tft.color565(96, 218, 255) : tft.color565(255, 76, 88));

        canvas.setTextSize(2);
        int jx = 98 - ((int)strlen(jTxt) * 12) / 2;
        canvas.setTextColor(TFT_BLACK);
        canvas.setCursor(jx + 1, 96);
        canvas.print(jTxt);
        canvas.setTextColor(jCol);
        canvas.setCursor(jx, 95);
        canvas.print(jTxt);
    }
}

inline bool handlePrBenchRushTouch(uint16_t tx, uint16_t ty, bool isNewPress, bool &goBack)
{
    goBack = false;
    if (!isNewPress)
        return false;

    unsigned long now = millis();

    if (benchGame.phase == BENCH_PHASE_START)
    {
        if (tx >= 18 && tx <= 112 && ty >= 222 && ty <= 260)
        {
            benchGame.active = false;
            goBack = true;
            return true;
        }
        if (tx >= 128 && tx <= 222 && ty >= 222 && ty <= 260)
        {
            startPrBenchGame(now);
            return true;
        }
        return true;
    }

    if (benchGame.phase == BENCH_PHASE_GIFT)
    {
        enterPrBenchFinishedCard(now);
        return true;
    }

    if (benchGame.phase == BENCH_PHASE_FINISHED)
    {
        if (tx >= 18 && tx <= 112 && ty >= 222 && ty <= 260)
        {
            startPrBenchGame(now);
            return true;
        }
        if (tx >= 128 && tx <= 222 && ty >= 222 && ty <= 260)
        {
            benchGame.active = false;
            goBack = true;
            return true;
        }
        return true;
    }

    if (benchGame.phase == BENCH_PHASE_PLAYING)
    {
        if (now < benchGame.stuckUntilMs)
            return true;

        float p = benchGame.barPhase;
        float distDrive = fabsf(p - 0.50f);
        float distLock = min(p, 1.0f - p);

        if (!benchGame.driveHitThisCycle && distDrive <= 0.13f)
        {
            benchGame.driveHitThisCycle = true;
            if (distDrive <= 0.055f)
            {
                benchGame.lastJudge = BENCH_JUDGE_PERFECT;
                benchGame.combo++;
                benchGame.barPhase = min(0.75f, benchGame.barPhase + 0.06f);
            }
            else
            {
                benchGame.lastJudge = BENCH_JUDGE_GOOD;
                benchGame.combo++;
            }
            benchGame.maxCombo = max(benchGame.maxCombo, benchGame.combo);
            benchGame.judgeShowUntilMs = now + 380UL;
            return true;
        }

        if (!benchGame.lockHitThisCycle && distLock <= 0.13f)
        {
            benchGame.lockHitThisCycle = true;
            benchGame.totalReps++;
            benchGame.repsAtCurrentWeight++;

            if (distLock <= 0.055f)
            {
                benchGame.lastJudge = BENCH_JUDGE_PERFECT;
                benchGame.combo++;
            }
            else
            {
                benchGame.lastJudge = BENCH_JUDGE_GOOD;
                benchGame.combo++;
            }
            benchGame.maxCombo = max(benchGame.maxCombo, benchGame.combo);
            benchGame.judgeShowUntilMs = now + 420UL;

            if (benchGame.repsAtCurrentWeight >= 2)
            {
                benchGame.repsAtCurrentWeight = 0;
                benchGame.currentWeightKg = getNextBenchWeight(benchGame.currentWeightKg);
                benchGame.maxPrKg = max(benchGame.maxPrKg, benchGame.currentWeightKg);
                benchGame.barSpeed = min(1.55f, benchGame.barSpeed + 0.11f);
            }
            return true;
        }

        benchGame.combo = 0;
        benchGame.lastJudge = BENCH_JUDGE_STUCK;
        benchGame.judgeShowUntilMs = now + 420UL;
        benchGame.stuckUntilMs = now + 260UL;
        return true;
    }

    return false;
}