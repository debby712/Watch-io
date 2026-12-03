#ifndef MTR_GAME_H
#define MTR_GAME_H

#include <Arduino.h>
#include "evolution.h"

// 外部來自 main.cpp 的繪圖與寵物變數
extern LGFX tft;
extern LGFX_Sprite canvas;
extern PetData myPet;
extern unsigned long elapsedStageMs;
extern unsigned long actionEndTime;
extern unsigned long lastAnimTime;
extern int animFrame;
extern String currentAction;
extern const uint16_t bgMenu240x280[];
extern void savePet();
extern void markMainScreenDirty();
extern bool hasItemInBag(int itemId);
extern bool addItemToBag(int itemId);
extern void drawSteroidIcon8(int cx, int cy, int scale);

// 特殊一次性道具 ID：完成 Game 前連續 30 Combo 滿分獎勵 Steroid
static const int MTR_STEROID_ITEM_ID = STEROID_ITEM_ID;
static const int MTR_STEROID_COMBO_REQ = 2;

// 一次性消耗 1 個 Steroid 並直接升 1 個 Stage
inline bool consumeAndUseSteroid()
{
    if (myPet.steroidQty <= 0)
        return false;

    myPet.steroidQty--;
    if (myPet.stage < MAX_STAGE)
    {
        myPet.stage++;
        elapsedStageMs = 0;
    }
    myPet.happiness = min(100, myPet.happiness + 15);
    currentAction = "STEROID";
    actionEndTime = millis() + 2800;
    lastAnimTime = millis();
    animFrame = 0;
    savePet();
    markMainScreenDirty();
    return true;
}

// ==========================================
// 1. 遊戲設定與資料結構
// ==========================================
static const unsigned long MTR_GAME_DURATION_MS = 30000; // 30 秒限時
static const int MTR_MAX_PASSENGERS = 8;

struct MtrPassenger
{
    bool active;
    int lane;
    float x;
    float y;
    float speed;
    float weaveAmp;
    float weaveFreq;
    float baseX;
    int state;
    float vx, vy;
    int shirtType;
    int animOffset;
};

static bool mtrStartPageActive = false;
static bool mtrGameActive = false;
static bool mtrSteroidCardActive = false;
static bool mtrGameOver = false;
static unsigned long mtrStartMs = 0;
static unsigned long mtrLastUpdateMs = 0;
static unsigned long mtrNextSpawnMs = 0;
static unsigned long mtrSteroidCardShowMs = 0;

static int mtrScore = 0;
static int mtrCombo = 0;
static int mtrMaxCombo = 0;
static int mtrEarnedCoins = 0;
static bool mtrCoinsAwarded = false;
static bool mtrEarnedSteroid = false;

static float mtrPlayerX = 120.0f;
static float mtrPlayerTargetX = 120.0f;
static bool mtrPlayerSteerActive = false;

static unsigned long mtrShakeUntilMs = 0;
static int mtrHitEffectX = 0;
static int mtrHitEffectY = 0;
static unsigned long mtrHitEffectUntilMs = 0;

static MtrPassenger mtrPassengers[MTR_MAX_PASSENGERS];

// ==========================================
// 2. 進入 StartPage / 正式開始遊戲
// ==========================================
inline void startMtrAlightGame()
{
    mtrStartPageActive = true;
    mtrGameActive = false;
    mtrSteroidCardActive = false;
    mtrGameOver = false;
    mtrEarnedSteroid = false;
    mtrPlayerX = 120.0f;
    mtrPlayerTargetX = 120.0f;
    mtrPlayerSteerActive = false;
    mtrShakeUntilMs = 0;
    mtrHitEffectUntilMs = 0;
}

inline void launchMtrAlightGameplay()
{
    unsigned long now = millis();
    mtrStartPageActive = false;
    mtrGameActive = true;
    mtrSteroidCardActive = false;
    mtrGameOver = false;
    mtrStartMs = now;
    mtrLastUpdateMs = now;
    mtrNextSpawnMs = now + 320;

    mtrScore = 0;
    mtrCombo = 0;
    mtrMaxCombo = 0;
    mtrEarnedCoins = 0;
    mtrCoinsAwarded = false;
    mtrEarnedSteroid = false;

    mtrPlayerX = 120.0f;
    mtrPlayerTargetX = 120.0f;
    mtrPlayerSteerActive = false;

    mtrShakeUntilMs = 0;
    mtrHitEffectUntilMs = 0;

    for (int i = 0; i < MTR_MAX_PASSENGERS; i++)
    {
        mtrPassengers[i].active = false;
    }
}

// ==========================================
// 3. 生成搶閘乘客
// ==========================================
inline void spawnMtrPassenger(unsigned long now)
{
    int slot = -1;
    for (int i = 0; i < MTR_MAX_PASSENGERS; i++)
    {
        if (!mtrPassengers[i].active)
        {
            slot = i;
            break;
        }
    }
    if (slot < 0)
        return;

    float elapsedSec = (now - mtrStartMs) / 1000.0f;
    float difficulty = constrain(elapsedSec / 28.0f, 0.0f, 1.2f);

    int lane = random(0, 4);
    const float laneX[4] = {80.0f, 106.0f, 134.0f, 160.0f};
    float startX = laneX[lane] + random(-4, 5);

    mtrPassengers[slot].active = true;
    mtrPassengers[slot].lane = lane;
    mtrPassengers[slot].baseX = startX;
    mtrPassengers[slot].x = startX;
    mtrPassengers[slot].y = 246.0f;
    mtrPassengers[slot].speed = 78.0f + difficulty * 68.0f + random(0, 24);

    bool canWeave = (elapsedSec > 5.0f) && (random(0, 100) < 40);
    mtrPassengers[slot].weaveAmp = canWeave ? (float)random(4, 9) : 0.0f;
    mtrPassengers[slot].weaveFreq = canWeave ? (0.006f + random(0, 5) * 0.001f) : 0.0f;

    mtrPassengers[slot].state = 0;
    mtrPassengers[slot].vx = 0.0f;
    mtrPassengers[slot].vy = 0.0f;
    mtrPassengers[slot].shirtType = random(0, 4);
    mtrPassengers[slot].animOffset = random(0, 4);
}

// ==========================================
// 4. 更新主角攔截平移、乘客物理與倒數計時
// ==========================================
inline void updateMtrAlightGame()
{
    unsigned long now = millis();

    if (mtrSteroidCardActive)
    {
        if (now - mtrSteroidCardShowMs >= 2200)
        {
            mtrSteroidCardActive = false;
            mtrGameOver = true;
        }
        return;
    }

    if (!mtrGameActive)
        return;

    float dt = (now - mtrLastUpdateMs) / 1000.0f;
    if (dt > 0.1f)
        dt = 0.1f;
    mtrLastUpdateMs = now;

    // 30 秒倒數結束：僅當完成 Game 前連續 Combo >= 30 才獲得 Steroid
    if (now - mtrStartMs >= MTR_GAME_DURATION_MS)
    {
        mtrGameActive = false;
        mtrPlayerSteerActive = false;
        mtrEarnedSteroid = (mtrCombo >= MTR_STEROID_COMBO_REQ);

        if (!mtrCoinsAwarded)
        {
            mtrCoinsAwarded = true;
            mtrEarnedCoins = mtrScore * 15 + mtrMaxCombo * 12;
            if (mtrEarnedCoins > 0)
            {
                myPet.coins += mtrEarnedCoins;
            }
            if (mtrEarnedSteroid)
            {
                myPet.steroidQty = min(99, myPet.steroidQty + 1);
            }
            if (mtrEarnedCoins > 0 || mtrEarnedSteroid)
            {
                savePet();
                markMainScreenDirty();
            }
        }

        if (mtrEarnedSteroid)
        {
            mtrSteroidCardActive = true;
            mtrSteroidCardShowMs = now;
            mtrGameOver = false;
        }
        else
        {
            mtrSteroidCardActive = false;
            mtrGameOver = true;
        }
        return;
    }

    float elapsedSec = (now - mtrStartMs) / 1000.0f;
    float difficulty = constrain(elapsedSec / 28.0f, 0.0f, 1.2f);

    if (mtrPlayerSteerActive)
    {
        float steerSpeed = 340.0f + difficulty * 120.0f;
        float diffX = mtrPlayerTargetX - mtrPlayerX;
        float stepX = steerSpeed * dt;
        if (fabsf(diffX) <= stepX)
        {
            mtrPlayerX = mtrPlayerTargetX;
            mtrPlayerSteerActive = false;
        }
        else
        {
            mtrPlayerX += (diffX > 0.0f ? 1.0f : -1.0f) * stepX;
        }
    }

    if (now >= mtrNextSpawnMs)
    {
        spawnMtrPassenger(now);
        int minInterval = max(230, 560 - (int)(elapsedSec * 11));
        int maxInterval = max(420, 860 - (int)(elapsedSec * 14));
        mtrNextSpawnMs = now + random(minInterval, maxInterval);
    }

    for (int i = 0; i < MTR_MAX_PASSENGERS; i++)
    {
        if (!mtrPassengers[i].active)
            continue;

        MtrPassenger &p = mtrPassengers[i];
        if (p.state == 0)
        {
            p.y -= p.speed * dt;
            if (p.weaveAmp > 0.0f)
            {
                p.x = p.baseX + sinf((float)(now + p.animOffset * 180) * p.weaveFreq) * p.weaveAmp;
                p.x = constrain(p.x, 74.0f, 166.0f);
            }

            // Miss：乘客衝過閘線，Combo 重置為 0
            if (p.y <= 118.0f)
            {
                p.active = false;
                mtrCombo = 0;
                if (mtrScore > 0)
                {
                    mtrScore--;
                }
            }
        }
        else if (p.state == 1)
        {
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vy += 280.0f * dt;

            if (p.x < -30.0f || p.x > 270.0f || p.y > 300.0f)
            {
                p.active = false;
            }
        }
    }
}

// ==========================================
// 5. 觸控點擊判定
// ==========================================
inline bool handleMtrGameTouch(int tx, int ty)
{
    unsigned long now = millis();

    if (mtrStartPageActive)
    {
        if (tx >= 18 && tx <= 112 && ty >= 222 && ty <= 260)
        {
            mtrStartPageActive = false;
            return false;
        }
        if (tx >= 128 && tx <= 222 && ty >= 222 && ty <= 260)
        {
            launchMtrAlightGameplay();
            return true;
        }
        return true;
    }

    if (mtrSteroidCardActive)
    {
        mtrSteroidCardActive = false;
        mtrGameOver = true;
        return true;
    }

    if (mtrGameOver)
    {
        if (tx >= 18 && tx <= 112 && ty >= 222 && ty <= 260)
        {
            launchMtrAlightGameplay();
            return true;
        }
        if (tx >= 128 && tx <= 222 && ty >= 222 && ty <= 260)
        {
            mtrGameActive = false;
            mtrGameOver = false;
            return false;
        }
        return true;
    }

    int hitIdx = -1;
    float bestDist = 38.0f;

    for (int i = 0; i < MTR_MAX_PASSENGERS; i++)
    {
        if (!mtrPassengers[i].active || mtrPassengers[i].state != 0)
            continue;

        float dx = (float)tx - mtrPassengers[i].x;
        float dy = (float)ty - mtrPassengers[i].y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < bestDist)
        {
            bestDist = dist;
            hitIdx = i;
        }
    }

    if (hitIdx >= 0)
    {
        MtrPassenger &p = mtrPassengers[hitIdx];
        p.state = 1;

        float sideDir = (p.x < 120.0f) ? -1.0f : 1.0f;
        if (abs((int)p.x - 120) < 12)
        {
            sideDir = (random(0, 2) == 0) ? -1.0f : 1.0f;
        }
        p.vx = sideDir * (155.0f + random(0, 75));
        p.vy = -165.0f - random(0, 65);

        mtrPlayerTargetX = constrain(p.x, 74.0f, 166.0f);
        mtrPlayerSteerActive = true;

        mtrScore++;
        mtrCombo++;
        if (mtrCombo > mtrMaxCombo)
            mtrMaxCombo = mtrCombo;

        mtrShakeUntilMs = now + 90;
        mtrHitEffectX = (int)p.x;
        mtrHitEffectY = (int)p.y;
        mtrHitEffectUntilMs = now + 240;
    }

    return true;
}

// ==========================================
// 6. 像素字體、StartPage、藥瓶獎勵卡與 OverLay 繪圖
// ==========================================
static const uint8_t *getPosterGlyph7x7(char ch)
{
    static const uint8_t G_H[7] = {0x63, 0x63, 0x63, 0x7F, 0x63, 0x63, 0x63};
    static const uint8_t G_M[7] = {0x41, 0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63};
    static const uint8_t G_R[7] = {0x7E, 0x63, 0x63, 0x7E, 0x6C, 0x66, 0x63};
    static const uint8_t G_S[7] = {0x3E, 0x63, 0x60, 0x3E, 0x03, 0x63, 0x3E};
    static const uint8_t G_T[7] = {0x7F, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C};
    static const uint8_t G_U[7] = {0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x3E};
    static const uint8_t G_SP[7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    switch (ch)
    {
    case 'H':
        return G_H;
    case 'M':
        return G_M;
    case 'R':
        return G_R;
    case 'S':
        return G_S;
    case 'T':
        return G_T;
    case 'U':
        return G_U;
    default:
        return G_SP;
    }
}

inline void drawPosterPixelWord(const char *word, int centerX, int topY, int px,
                                uint16_t mainCol, uint16_t shadeCol, uint16_t outlineCol)
{
    int len = (int)strlen(word);
    int cellW = 7 * px;
    int gap = 2 * px;
    int totalW = len * cellW + (len - 1) * gap;
    int startX = centerX - totalW / 2;

    for (int i = 0; i < len; i++)
    {
        const uint8_t *g = getPosterGlyph7x7(word[i]);
        int gx = startX + i * (cellW + gap);

        for (int r = 0; r < 7; r++)
        {
            for (int c = 0; c < 7; c++)
            {
                if (!((g[r] >> (6 - c)) & 0x01))
                    continue;

                int x0 = gx + c * px;
                int y0 = topY + r * px;

                if (r == 0 || !((g[r - 1] >> (6 - c)) & 0x01))
                    canvas.fillRect(x0, y0 - px, px, px, outlineCol);
                if (r == 6 || !((g[r + 1] >> (6 - c)) & 0x01))
                    canvas.fillRect(x0, y0 + px, px, px, outlineCol);
                if (c == 0 || !((g[r] >> (6 - (c - 1))) & 0x01))
                    canvas.fillRect(x0 - px, y0, px, px, outlineCol);
                if (c == 6 || !((g[r] >> (6 - (c + 1))) & 0x01))
                    canvas.fillRect(x0 + px, y0, px, px, outlineCol);
            }
        }
    }

    for (int i = 0; i < len; i++)
    {
        const uint8_t *g = getPosterGlyph7x7(word[i]);
        int gx = startX + i * (cellW + gap);

        for (int r = 0; r < 7; r++)
        {
            uint16_t fill = (r >= 5) ? shadeCol : mainCol;
            for (int c = 0; c < 7; c++)
            {
                if ((g[r] >> (6 - c)) & 0x01)
                {
                    canvas.fillRect(gx + c * px, topY + r * px, px, px, fill);
                }
            }
        }
    }
}

inline void drawPosterMtrTrain(int cx, int bottomY)
{
    const int w = 136;
    const int h = 44;
    const int x0 = cx - w / 2;
    const int y0 = bottomY - h;

    uint16_t outlineDark = tft.color565(12, 16, 28);
    uint16_t bodySilver = tft.color565(234, 238, 244);
    uint16_t bodyShade = tft.color565(188, 194, 204);
    uint16_t mtrRed = tft.color565(204, 34, 48);
    uint16_t winGlass = tft.color565(42, 56, 76);
    uint16_t winGlint = tft.color565(120, 152, 192);
    uint16_t headLight = tft.color565(255, 236, 130);

    canvas.fillRoundRect(x0 - 2, y0 - 2, w + 4, h + 4, 8, outlineDark);
    canvas.fillRoundRect(x0, y0, w, h, 7, bodySilver);
    canvas.fillRect(x0 + 4, y0 + h - 8, w - 8, 6, bodyShade);

    canvas.fillRoundRect(x0 + 24, y0 - 6, 36, 6, 3, bodyShade);
    canvas.fillRoundRect(x0 + 76, y0 - 6, 36, 6, 3, bodyShade);

    canvas.fillRect(x0 + 2, y0 + 21, w - 4, 6, mtrRed);

    canvas.fillRoundRect(x0 + 12, y0 + 8, 24, 11, 2, winGlass);
    canvas.fillRect(x0 + 14, y0 + 10, 6, 2, winGlint);

    canvas.fillRoundRect(x0 + 44, y0 + 7, 16, 27, 2, tft.color565(80, 88, 102));
    canvas.fillRect(x0 + 47, y0 + 9, 10, 10, winGlass);

    canvas.fillRoundRect(x0 + 68, y0 + 8, 24, 11, 2, winGlass);
    canvas.fillRect(x0 + 70, y0 + 10, 6, 2, winGlint);

    canvas.fillRoundRect(x0 + 100, y0 + 7, 16, 27, 2, tft.color565(80, 88, 102));
    canvas.fillRect(x0 + 103, y0 + 9, 10, 10, winGlass);

    canvas.fillCircle(x0 + w - 10, y0 + 33, 3, headLight);
}

inline void renderMtrStartPage()
{
    uint16_t posterNavy = tft.color565(18, 24, 44);
    uint16_t grassBright = tft.color565(126, 206, 48);
    uint16_t grassDark = tft.color565(68, 138, 24);
    uint16_t dirtMain = tft.color565(142, 82, 42);
    uint16_t dirtDark = tft.color565(92, 48, 24);

    canvas.fillScreen(posterNavy);

    drawPosterPixelWord("MTR", 120, 18, 4,
                        tft.color565(250, 252, 255),
                        tft.color565(204, 214, 228),
                        tft.color565(8, 12, 24));

    drawPosterPixelWord("RUSH", 120, 64, 4,
                        tft.color565(242, 92, 42),
                        tft.color565(196, 62, 24),
                        tft.color565(8, 12, 24));

    const int groundTop = 166;
    drawPosterMtrTrain(120, groundTop);

    canvas.fillRect(0, groundTop, 240, 6, grassBright);
    canvas.fillRect(0, groundTop + 6, 240, 4, grassDark);
    for (int gx = 0; gx < 240; gx += 12)
    {
        canvas.fillRect(gx, groundTop + 10, 6, 2, grassDark);
    }

    canvas.fillRect(0, groundTop + 12, 240, 26, dirtMain);
    for (int dy = groundTop + 15; dy < groundTop + 36; dy += 7)
    {
        for (int dx = 4; dx < 240; dx += 14)
        {
            canvas.fillRect(dx, dy, 4, 3, dirtDark);
        }
    }

    canvas.fillRoundRect(18, 222, 94, 38, 10, tft.color565(140, 45, 55));
    canvas.drawRoundRect(18, 222, 94, 38, 10, TFT_WHITE);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(41, 233);
    canvas.print("BACK");

    canvas.fillRoundRect(128, 222, 94, 38, 10, tft.color565(36, 138, 86));
    canvas.drawRoundRect(128, 222, 94, 38, 10, TFT_WHITE);
    canvas.setCursor(145, 233);
    canvas.print("START");
}

inline void renderMtrSteroidEarnedCard()
{
    canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

    const int cardX = 20;
    const int cardY = 34;
    const int cardW = 200;
    const int cardH = 196;

    uint16_t shadowCol = tft.color565(34, 76, 146);
    uint16_t cardBg = tft.color565(248, 250, 252);
    uint16_t innerBorder = tft.color565(135, 178, 220);
    uint16_t titleCol = tft.color565(18, 28, 48);

    canvas.fillRoundRect(cardX, cardY + 5, cardW, cardH, 14, shadowCol);
    canvas.fillRoundRect(cardX, cardY, cardW, cardH, 14, cardBg);
    canvas.drawRoundRect(cardX + 3, cardY + 3, cardW - 6, cardH - 6, 11, innerBorder);

    drawSteroidIcon8(120, cardY + 80, 6);

    const char *label = "Steroid";
    canvas.setTextSize(2);
    canvas.setTextColor(titleCol);
    int tx = 120 - ((int)strlen(label) * 12) / 2;
    canvas.setCursor(tx, cardY + 154);
    canvas.print(label);
}

inline void drawComicSmokeBurst(int cx, int cy)
{
    uint16_t outlineBlack = TFT_BLACK;
    uint16_t cloudWhite = tft.color565(248, 248, 248);
    uint16_t cloudShade = tft.color565(204, 206, 212);

    canvas.fillCircle(cx - 11, cy + 2, 10, outlineBlack);
    canvas.fillCircle(cx - 2, cy - 6, 11, outlineBlack);
    canvas.fillCircle(cx + 9, cy + 3, 9, outlineBlack);
    canvas.fillCircle(cx - 1, cy + 5, 10, outlineBlack);

    canvas.fillCircle(cx - 11, cy + 2, 8, cloudShade);
    canvas.fillCircle(cx - 2, cy - 6, 9, cloudWhite);
    canvas.fillCircle(cx + 9, cy + 3, 7, cloudShade);
    canvas.fillCircle(cx - 1, cy + 5, 8, cloudWhite);
    canvas.fillCircle(cx - 4, cy - 4, 7, cloudWhite);

    canvas.drawLine(cx + 6, cy - 8, cx + 16, cy - 20, outlineBlack);
    canvas.drawLine(cx + 7, cy - 7, cx + 17, cy - 19, outlineBlack);
    canvas.drawLine(cx + 10, cy - 4, cx + 22, cy - 14, outlineBlack);
    canvas.drawLine(cx + 12, cy + 1, cx + 25, cy - 7, outlineBlack);
}

inline void drawMtrTrainAndPlatform(int shakeX, int shakeY)
{
    uint16_t platformCol = tft.color565(188, 194, 202);
    uint16_t tileLineCol = tft.color565(156, 164, 174);
    canvas.fillRect(0, 120, 240, 160, platformCol);

    for (int ty = 148; ty < 280; ty += 28)
    {
        canvas.drawFastHLine(0, ty, 240, tileLineCol);
    }
    for (int tx = 30; tx < 240; tx += 45)
    {
        canvas.drawLine(tx, 120, tx - 18, 280, tileLineCol);
    }

    uint16_t yellowLine = tft.color565(245, 198, 24);
    uint16_t yellowDot = tft.color565(212, 160, 12);
    canvas.fillRect(0, 122 + shakeY, 240, 12, yellowLine);
    for (int dx = 6; dx < 240; dx += 12)
    {
        canvas.fillRect(dx, 125 + shakeY, 4, 2, yellowDot);
        canvas.fillRect(dx, 129 + shakeY, 4, 2, yellowDot);
    }

    uint16_t trainBody = tft.color565(232, 236, 242);
    uint16_t mtrRedStripe = tft.color565(198, 32, 46);
    uint16_t doorFrame = tft.color565(68, 76, 88);
    uint16_t doorInterior = tft.color565(34, 42, 56);

    canvas.fillRect(shakeX, 32 + shakeY, 240, 88, trainBody);
    canvas.fillRect(shakeX, 62 + shakeY, 240, 10, mtrRedStripe);
    canvas.fillRect(shakeX, 114 + shakeY, 240, 6, tft.color565(90, 98, 110));

    canvas.fillRoundRect(10 + shakeX, 42 + shakeY, 36, 40, 6, tft.color565(46, 58, 74));
    canvas.drawRoundRect(10 + shakeX, 42 + shakeY, 36, 40, 6, doorFrame);
    canvas.fillRoundRect(194 + shakeX, 42 + shakeY, 36, 40, 6, tft.color565(46, 58, 74));
    canvas.drawRoundRect(194 + shakeX, 42 + shakeY, 36, 40, 6, doorFrame);

    canvas.fillRect(54 + shakeX, 36 + shakeY, 132, 82, doorFrame);
    canvas.fillRect(62 + shakeX, 40 + shakeY, 116, 78, doorInterior);
}

inline void drawMtrPassengerSprite(const MtrPassenger &p, unsigned long now)
{
    int cx = (int)p.x;
    int cy = (int)p.y;

    float scale = 0.85f + ((cy - 118.0f) / 130.0f) * 0.35f;
    scale = constrain(scale, 0.8f, 1.25f);

    uint16_t shirtColors[4] = {
        tft.color565(235, 86, 68),
        tft.color565(56, 132, 224),
        tft.color565(242, 178, 42),
        tft.color565(142, 78, 198)};
    uint16_t shirtCol = shirtColors[p.shirtType % 4];
    uint16_t skinCol = tft.color565(252, 214, 182);
    uint16_t hairCol = tft.color565(32, 28, 34);
    uint16_t pantsCol = tft.color565(44, 52, 68);

    int wBody = (int)(18 * scale);
    int hBody = (int)(16 * scale);
    int rHead = (int)(7 * scale);

    canvas.fillEllipse(cx, cy + (int)(14 * scale), (int)(10 * scale), (int)(4 * scale), tft.color565(110, 116, 126));

    int step = (((now / 95) + p.animOffset) % 2 == 0) ? -3 : 3;
    if (p.state == 1)
        step = 5;

    canvas.fillRect(cx - wBody / 3 - 2, cy + (int)(6 * scale) + step, (int)(5 * scale), (int)(8 * scale), pantsCol);
    canvas.fillRect(cx + wBody / 3 - 3, cy + (int)(6 * scale) - step, (int)(5 * scale), (int)(8 * scale), pantsCol);

    canvas.fillRoundRect(cx - wBody / 2, cy - hBody / 2, wBody, hBody, 4, shirtCol);
    canvas.drawRoundRect(cx - wBody / 2, cy - hBody / 2, wBody, hBody, 4, TFT_BLACK);

    int headY = cy - hBody / 2 - rHead + 1;
    canvas.fillCircle(cx, headY, rHead, skinCol);
    canvas.fillArc(cx, headY, rHead, 0, 180, 360, hairCol);

    if (p.state == 1)
    {
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_RED);
        canvas.setCursor(cx - 6, headY - 3);
        canvas.print("XX");
    }
}

inline void drawMtrPlayerCharacter(int frame)
{
    int bobY = mtrPlayerSteerActive ? (((frame % 2) == 0) ? 0 : -2) : 0;
    drawPetCharacter((int)mtrPlayerX, 114 + bobY, myPet.type, "PLAY", frame, 1.15f);
}

// 圖二風格：左側閃電 + 右側膠囊進度條（Combo 0..30，30 為滿分）
inline void drawComboBoltCapsuleOverlay(int rightX, int topY, int combo, int maxComboReq)
{
    const int px = 2;
    const int boltW = 7 * px; // 14px
    const int boltH = 9 * px; // 18px
    const int gap = 6;
    const int barW = 104;
    const int barH = 14;

    int totalW = boltW + gap + barW;
    int bx = rightX - totalW;
    int by = topY;

    // 像素閃電圖示（參考圖二左側黃色閃電）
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

    // 膠囊進度條（參考圖二右側圓角黃色膠囊條）
    int barX = bx + boltW + gap;
    int barY = by;
    int rad = barH / 2;

    uint16_t trackDark = tft.color565(24, 30, 42);
    uint16_t trackBorder = tft.color565(150, 162, 182);
    uint16_t fillMain = (combo >= maxComboReq) ? tft.color565(82, 218, 154) : tft.color565(248, 194, 36);
    uint16_t fillGloss = (combo >= maxComboReq) ? tft.color565(186, 250, 218) : tft.color565(255, 240, 155);

    canvas.fillRoundRect(barX, barY, barW, barH, rad, trackDark);
    canvas.drawRoundRect(barX, barY, barW, barH, rad, trackBorder);

    int clampedCombo = constrain(combo, 0, maxComboReq);
    int innerW = barW - 4;
    int fillW = (clampedCombo > 0) ? max(rad * 2, (innerW * clampedCombo) / maxComboReq) : 0;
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

    // Combo 數值 / 30 顯示於膠囊下方右對齊
    char comboBuf[16];
    snprintf(comboBuf, sizeof(comboBuf), "%d/%d", combo, maxComboReq);
    canvas.setTextSize(1);
    canvas.setTextColor((combo >= maxComboReq) ? tft.color565(82, 218, 154) : TFT_WHITE);
    int txtW = (int)strlen(comboBuf) * 6;
    canvas.setCursor(barX + barW - txtW, barY + barH + 3);
    canvas.print(comboBuf);
}

// ==========================================
// 7. 主渲染函式
// ==========================================
inline void renderMtrAlightGame()
{
    unsigned long now = millis();

    if (mtrStartPageActive)
    {
        renderMtrStartPage();
        return;
    }

    if (mtrSteroidCardActive)
    {
        renderMtrSteroidEarnedCard();
        return;
    }

    if (mtrGameOver)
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
        snprintf(line1, sizeof(line1), "OUT : %d", mtrScore);
        snprintf(line2, sizeof(line2), "COMBO : %d", mtrMaxCombo);
        snprintf(line3, sizeof(line3), "+$%d", mtrEarnedCoins);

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
        return;
    }

    int shakeX = 0, shakeY = 0;
    if (now < mtrShakeUntilMs)
    {
        shakeX = random(-3, 4);
        shakeY = random(-2, 3);
    }

    drawMtrTrainAndPlatform(shakeX, shakeY);

    int animF = (now / 180) % 4;
    drawMtrPlayerCharacter(animF);

    int order[MTR_MAX_PASSENGERS];
    for (int i = 0; i < MTR_MAX_PASSENGERS; i++)
        order[i] = i;
    for (int i = 0; i < MTR_MAX_PASSENGERS - 1; i++)
    {
        for (int j = i + 1; j < MTR_MAX_PASSENGERS; j++)
        {
            if (mtrPassengers[order[i]].y > mtrPassengers[order[j]].y)
            {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
    for (int i = 0; i < MTR_MAX_PASSENGERS; i++)
    {
        int idx = order[i];
        if (mtrPassengers[idx].active)
        {
            drawMtrPassengerSprite(mtrPassengers[idx], now);
        }
    }

    if (now < mtrHitEffectUntilMs)
    {
        drawComicSmokeBurst(mtrHitEffectX, mtrHitEffectY - 10);
    }

    // 頂部 OverLay（加 Padding，無遮罩底條、無 ALIGHT / STEROID GET / X）
    const int topPadX = 12;
    const int topPadY = 10;

    long remainMs = (long)MTR_GAME_DURATION_MS - (long)(now - mtrStartMs);
    int remainSec = max(0, (int)((remainMs + 999) / 1000));

    // 左側：Pixel Time Countdown
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(topPadX + 1, topPadY + 1);
    canvas.printf("%02ds", remainSec);
    canvas.setTextColor(remainSec <= 5 ? TFT_RED : tft.color565(255, 222, 64));
    canvas.setCursor(topPadX, topPadY);
    canvas.printf("%02ds", remainSec);

    // 右側：圖二閃電 + 膠囊條顯示 Combo 進度（30 滿分）
    drawComboBoltCapsuleOverlay(240 - topPadX, topPadY, mtrCombo, MTR_STEROID_COMBO_REQ);
}

#endif