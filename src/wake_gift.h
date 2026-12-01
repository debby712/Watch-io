#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <string.h>

extern LGFX tft;
extern LGFX_Sprite canvas;
extern String currentAction;
extern unsigned long actionEndTime;
extern int animFrame;
extern unsigned long lastAnimTime;
extern void markMainScreenDirty();

// ==========================================
// 自訂設定區（只需改這裡即可控制只送花或自訂清單）
// ==========================================
// true  = 永遠只送第一項（花花）
// false = 從下面啟用清單中隨機挑選
static const bool WAKE_GIFT_ONLY_FLOWER = false;
static const unsigned long WAKE_GIFT_DURATION_MS = 2200;

enum WakeGiftKind
{
    GIFT_KIND_FLOWER = 0, // 粉紅花花
    GIFT_KIND_HEART = 1,  // 愛心
    GIFT_KIND_CLOVER = 2, // 四葉草
    GIFT_KIND_STAR = 3    // 小星星
};

struct WakeGiftEntry
{
    int kind;
    const char *label;
    bool enabled;
};

// 自訂禮物清單：改 label 或把 enabled 設為 false 即可停用該項
static const WakeGiftEntry WAKE_GIFT_LIST[] = {
    {GIFT_KIND_FLOWER, "FLOWER!", true},
    {GIFT_KIND_HEART, "LOVE U!", true},
    {GIFT_KIND_CLOVER, "LUCKY!", true},
    {GIFT_KIND_STAR, "STAR!", true},
};
static const int WAKE_GIFT_LIST_COUNT = sizeof(WAKE_GIFT_LIST) / sizeof(WAKE_GIFT_LIST[0]);

// ==========================================
// 狀態與繪圖邏輯
// ==========================================
static bool wakeGiftActive = false;
static unsigned long wakeGiftEndTime = 0;
static int wakeGiftSelectedIdx = 0;
static String actionBeforeWakeGift = "IDLE";

inline void triggerWakeGift(unsigned long now)
{
    actionBeforeWakeGift = (currentAction == "GIFT") ? "IDLE" : currentAction;

    if (WAKE_GIFT_ONLY_FLOWER)
    {
        wakeGiftSelectedIdx = 0;
    }
    else
    {
        int enabledIndices[WAKE_GIFT_LIST_COUNT];
        int enabledCount = 0;
        for (int i = 0; i < WAKE_GIFT_LIST_COUNT; i++)
        {
            if (WAKE_GIFT_LIST[i].enabled)
            {
                enabledIndices[enabledCount++] = i;
            }
        }
        wakeGiftSelectedIdx = (enabledCount > 0) ? enabledIndices[random(0, enabledCount)] : 0;
    }

    wakeGiftActive = true;
    wakeGiftEndTime = now + WAKE_GIFT_DURATION_MS;
    currentAction = "GIFT";
    animFrame = 0;
    lastAnimTime = now;
    markMainScreenDirty();
}

inline void updateWakeGift(unsigned long now)
{
    if (!wakeGiftActive)
        return;

    if (now >= wakeGiftEndTime)
    {
        wakeGiftActive = false;
        currentAction = actionBeforeWakeGift;
        if (currentAction == "IDLE")
        {
            actionEndTime = 0;
        }
        markMainScreenDirty();
    }
}

inline bool isWakeGiftActive()
{
    return wakeGiftActive;
}

inline void drawWakeGiftOverlay(int cx, int cy, int frame)
{
    if (!wakeGiftActive)
        return;

    const WakeGiftEntry &entry = WAKE_GIFT_LIST[wakeGiftSelectedIdx];
    int bob = (frame % 2 == 0) ? -3 : 2;
    int gx = cx;
    int gy = cy + bob;

    // 白底圓邊＋藍色 Shadow 卡片底框
    canvas.fillRoundRect(gx - 22, gy - 20, 44, 44, 12, tft.color565(34, 76, 146));
    canvas.fillRoundRect(gx - 22, gy - 22, 44, 44, 12, tft.color565(248, 250, 252));
    canvas.drawRoundRect(gx - 22, gy - 22, 44, 44, 12, tft.color565(135, 178, 220));

    if (entry.kind == GIFT_KIND_FLOWER)
    {
        uint16_t petal = tft.color565(245, 115, 165);
        uint16_t center = tft.color565(250, 205, 50);
        uint16_t stem = tft.color565(65, 175, 95);
        canvas.fillCircle(gx, gy - 9, 5, petal);
        canvas.fillCircle(gx, gy + 3, 5, petal);
        canvas.fillCircle(gx - 6, gy - 3, 5, petal);
        canvas.fillCircle(gx + 6, gy - 3, 5, petal);
        canvas.fillCircle(gx, gy - 3, 4, center);
        canvas.fillRect(gx - 1, gy + 3, 3, 11, stem);
    }
    else if (entry.kind == GIFT_KIND_HEART)
    {
        uint16_t heart = tft.color565(235, 65, 95);
        canvas.fillCircle(gx - 5, gy - 4, 6, heart);
        canvas.fillCircle(gx + 5, gy - 4, 6, heart);
        canvas.fillTriangle(gx - 11, gy - 2, gx + 11, gy - 2, gx, gy + 11, heart);
    }
    else if (entry.kind == GIFT_KIND_CLOVER)
    {
        uint16_t leaf = tft.color565(60, 185, 95);
        uint16_t stem = tft.color565(40, 135, 65);
        canvas.fillCircle(gx - 4, gy - 6, 4, leaf);
        canvas.fillCircle(gx + 4, gy - 6, 4, leaf);
        canvas.fillCircle(gx - 4, gy + 2, 4, leaf);
        canvas.fillCircle(gx + 4, gy + 2, 4, leaf);
        canvas.fillRect(gx - 1, gy + 4, 3, 9, stem);
    }
    else
    {
        uint16_t star = tft.color565(255, 205, 45);
        canvas.fillTriangle(gx, gy - 14, gx - 10, gy + 5, gx + 10, gy + 5, star);
        canvas.fillTriangle(gx, gy + 10, gx - 10, gy - 7, gx + 10, gy - 7, star);
    }

    // 底部文字標籤（白底黑字）
    int tw = (int)strlen(entry.label) * 6;
    int lx = constrain(cx - tw / 2 - 4, 16, 224 - (tw + 8));
    int ly = gy + 26;
    canvas.fillRoundRect(lx, ly, tw + 8, 14, 5, tft.color565(248, 250, 252));
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(lx + 4, ly + 3);
    canvas.print(entry.label);
}