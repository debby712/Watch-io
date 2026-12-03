#pragma once
#include <Arduino.h>

static const int MAX_BAG_ITEMS = 4;
static const int FOOD_COUNT = 8;
static const int MAX_STAGE = 4;                                       // 0..4 共 5 個 Stage
static const unsigned long EVOLVE_INTERVAL_MS = 10UL * 60UL * 1000UL; // 測試：10 分鐘進化一個 Stage
static const int STEROID_ITEM_ID = 99;

struct PetData
{
    int variant = 0; // 隨機款式
    bool initialized = false;
    int type = 0;  // 0: CAT, 1: DOG, 2: LIFTER
    int stage = 0; // 0..4 五個 Stage 階段
    char name[12] = "MOCHI";
    int hunger = 80;
    int happiness = 80;
    int fatigue = 0; // 0..100 疲倦度
    int coins = 2000;
    int bagItems[MAX_BAG_ITEMS] = {0, 0, 0, 0};
    int foodQty[FOOD_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0};
    int steroidQty = 0; // 一次性使用道具 Steroid 數量
    int testQty = 0;
};

enum FaceExpression
{
    EXPR_NORMAL = 0,
    EXPR_HAPPY = 1,
    EXPR_TIRED = 2,
    EXPR_HUNGRY = 3,
    EXPR_SAD_TEARS = 4
};

struct StageVisualStyle
{
    uint16_t mainCol;
    uint16_t accentCol;
    uint16_t eyeHiCol;
    int scale;
};

extern PetData myPet;

inline int getPetStage()
{
    return constrain(myPet.stage, 0, MAX_STAGE);
}

inline const char *getStageLabel(int type, int stage)
{
    int s = constrain(stage, 0, MAX_STAGE);
    if (type == 2)
    {
        switch (s)
        {
        case 0:
            return "LEAN";
        case 1:
            return "NORMAL";
        case 2:
            return "FIT";
        case 3:
            return "BUFF";
        default:
            return "JACKED";
        }
    }
    else
    {
        switch (s)
        {
        case 0:
            return "BB";
        case 1:
            return "8M";
        case 2:
            return "2Y";
        case 3:
            return "ADULT";
        default:
            return "SENIOR";
        }
    }
}

// 貓狗：Stage 0 最快掉 -> Stage 4 最慢掉
// 人：Stage 0 最慢掉 -> Stage 4 最快掉（與貓狗相反）
inline unsigned long getHungerDecayIntervalMs(int type, int stage)
{
    int s = constrain(stage, 0, MAX_STAGE);
    static const unsigned long petHungerMs[5] = {12000UL, 18000UL, 25000UL, 38000UL, 55000UL};
    static const unsigned long humanHungerMs[5] = {55000UL, 38000UL, 25000UL, 18000UL, 12000UL};
    return (type == 2) ? humanHungerMs[s] : petHungerMs[s];
}

inline unsigned long getHappyDecayIntervalMs(int type, int stage)
{
    int s = constrain(stage, 0, MAX_STAGE);
    static const unsigned long petHappyMs[5] = {14000UL, 20000UL, 28000UL, 42000UL, 60000UL};
    static const unsigned long humanHappyMs[5] = {60000UL, 42000UL, 28000UL, 20000UL, 14000UL};
    return (type == 2) ? humanHappyMs[s] : petHappyMs[s];
}

// 暫不做外觀上的進化：各 Stage 維持統一基礎色彩與 scale = 1
inline StageVisualStyle getStageVisualStyle(int type, int stage)
{
    (void)type;
    (void)stage;
    StageVisualStyle st;
    st.mainCol = 0xFFFF;
    st.accentCol = 0xC618;
    st.eyeHiCol = 0xFFFF;
    st.scale = 3;
    return st;
}

inline bool isHungerLow2Grid(int hunger)
{
    int litRice = constrain((hunger * 6 + 99) / 100, 0, 6);
    return litRice <= 2;
}

inline bool isHappyLow2Grid(int happy)
{
    int activeSegs = constrain((happy * 20 + 99) / 100, 0, 20);
    return activeSegs <= 2;
}

inline FaceExpression resolveFaceExpression(const String &state, int hunger, int happiness, int stage)
{
    if (state == "EAT" || state == "PET" || state == "PLAY" || state == "STEROID")
    {
        return EXPR_HAPPY;
    }
    if (isHungerLow2Grid(hunger) || isHappyLow2Grid(happiness))
    {
        return EXPR_SAD_TEARS;
    }
    if (hunger <= 25)
    {
        return EXPR_HUNGRY;
    }
    if (state == "SLEEP" || happiness <= 25 || stage == MAX_STAGE)
    {
        return EXPR_TIRED;
    }
    return EXPR_NORMAL;
}