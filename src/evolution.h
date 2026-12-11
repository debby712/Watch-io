#pragma once
#include <Arduino.h>

static const int MAX_BAG_ITEMS = 8;
static const int FOOD_COUNT = 12;
static const int MAX_STAGE = 4;                                       // 0..4 共 5 個 Stage
static const unsigned long EVOLVE_INTERVAL_MS = 10UL * 60UL * 1000UL; // 測試：10 分鐘進化一個 Stage
static const int STEROID_ITEM_ID = 99;
static const int EVO_UNLOCK_STAGE = 3; // Stage 3 解鎖 Steroid / Test
static const unsigned long NAP_DURATION_MS = 15UL * 60UL * 1000UL;

// 生存與退階/死亡設定：餓太久 或 太久沒休息，每滿 2 小時退一 Stage；Stage 0 再滿 2 小時死亡
static const unsigned long SURVIVAL_STEP_MS = 2UL * 60UL * 60UL * 1000UL;
static const int STARVE_HUNGER_THRESHOLD = 0;
static const int EXHAUST_FATIGUE_THRESHOLD = 100;

enum DeathReason
{
    DEATH_NONE = 0,
    DEATH_STARVED = 1,
    DEATH_EXHAUSTED = 2
};

// 毛髮階段：0 = 滿髮, 1 = 脫髮, 2 = 光頭
static const int HAIR_STAGE_FULL = 0;
static const int HAIR_STAGE_THIN = 1;
static const int HAIR_STAGE_BALD = 2;
static const int MAX_HAIR_STAGE = 2;

struct PetData
{
    int variant = 0; // 隨機款式
    bool initialized = false;
    int type = 0;      // 0: CAT, 1: DOG, 2: LIFTER
    int stage = 0;     // 0..4 五個 Stage 階段
    int evoPoints = 0; // 目前 Stage 累積的進化點數
    char name[12] = "MOCHI";
    int hunger = 80;
    int happiness = 80;
    int fatigue = 0; // 0..100 疲倦度
    int coins = 2000;
    int bagItems[MAX_BAG_ITEMS] = {0};
    int foodQty[FOOD_COUNT] = {0};
    int steroidQty = 0;   // 一次性使用道具 Steroid 數量
    int testQty = 0;      // 一次性使用道具 Test 數量
    int hairTonicQty = 0; // 一次性使用道具生髮水數量（放入 FEED 使用）
    int hairStage = 0;    // 0: 滿髮, 1: 脫髮, 2: 光頭
    bool isNapping = false;
    unsigned long napStartMs = 0;
    bool isDead = false;
    int deathReason = DEATH_NONE;
    unsigned long starveAccumMs = 0;  // 飢餓達標累計毫秒數
    unsigned long exhaustAccumMs = 0; // 疲勞達標累計毫秒數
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
extern int getWorkoutEvoGain(int itemId);

inline int getPetStage()
{
    return constrain(myPet.stage, 0, MAX_STAGE);
}

inline int getPetHairStage()
{
    return constrain(myPet.hairStage, HAIR_STAGE_FULL, MAX_HAIR_STAGE);
}

inline const char *getHairStageLabel(int hairStage)
{
    switch (constrain(hairStage, HAIR_STAGE_FULL, MAX_HAIR_STAGE))
    {
    case HAIR_STAGE_THIN:
        return "HAIR LOSS";
    case HAIR_STAGE_BALD:
        return "BALD";
    default:
        return "FULL HAIR";
    }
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

// 每升一級所需進化點數：
// Stage 0 -> 1 -> 2 -> 3 各需 100 點（合計 300 點 ≈ 約 7 天）
// Stage 3 -> 4 需 300 點（≈ 約 7 天，可用器材與 Steroid / Test 加速）
inline int getRequiredEvoPointsForStage(int stage)
{
    int s = constrain(stage, 0, MAX_STAGE);
    if (s >= MAX_STAGE)
    {
        return 999999;
    }
    if (s < EVO_UNLOCK_STAGE)
    {
        return 100;
    }
    return 300;
}

// 計算目前總進化點數（0..600）
inline int getTotalEvoPoints()
{
    int s = constrain(myPet.stage, 0, MAX_STAGE);
    if (s >= MAX_STAGE)
    {
        return 600;
    }

    int total = 0;
    for (int i = 0; i < s; ++i)
    {
        total += getRequiredEvoPointsForStage(i);
    }
    total += max(0, myPet.evoPoints);
    return min(600, total);
}

// 將進化點數換算為 KG：起算 50 KG，Stage 4 滿點（600 點）對應 800 KG
inline float getPetWeightKg()
{
    int totalPts = getTotalEvoPoints();
    return 50.0f + (totalPts * 750.0f) / 600.0f;
}

// 器材價值梯度：依指定器材 ID 回傳每次 Workout 獲得的進化點數
inline int getWorkoutEvoGainByIds(
    int itemId,
    int idDumbell,
    int idKettle,
    int idBarbell,
    int idBench,
    int idTreadmill)
{
    if (itemId == idDumbell)
        return 8;
    if (itemId == idKettle)
        return 11;
    if (itemId == idBarbell)
        return 15;
    if (itemId == idBench)
        return 18;
    if (itemId == idTreadmill)
        return 21;
    return 5;
}

// Stage < 3 時不可使用 Steroid / Test
inline bool canUseEnhancer(int stage)
{
    return stage >= EVO_UNLOCK_STAGE;
}

// 結算 myPet 進化點數並處理升級（支援跨階進位）
inline bool addEvolutionPoints(int gainPoints)
{
    if (gainPoints <= 0 || myPet.isDead)
    {
        return false;
    }
    if (myPet.stage >= MAX_STAGE)
    {
        myPet.stage = MAX_STAGE;
        myPet.evoPoints = 0;
        return false;
    }

    myPet.evoPoints += gainPoints;
    bool leveledUp = false;

    while (myPet.stage < MAX_STAGE)
    {
        int req = getRequiredEvoPointsForStage(myPet.stage);
        if (myPet.evoPoints >= req)
        {
            myPet.evoPoints -= req;
            myPet.stage++;
            leveledUp = true;
        }
        else
        {
            break;
        }
    }

    if (myPet.stage >= MAX_STAGE)
    {
        myPet.stage = MAX_STAGE;
        myPet.evoPoints = 0;
    }

    return leveledUp;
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
    if (state == "EAT" || state == "PET" || state == "PLAY" || state == "STEROID" || state == "TONIC")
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

// 生髮水毛髮恢復：BALD(2) -> THIN(1) -> FULL(0)
inline void restoreHairStageByTonic()
{
    if (myPet.hairStage > HAIR_STAGE_FULL)
    {
        myPet.hairStage = max(HAIR_STAGE_FULL, myPet.hairStage - 1);
    }
}

// 推進掉髮階段（供 Steroid / Test 等高負荷道具呼叫）：FULL(0) -> THIN(1) -> BALD(2)
inline void advanceHairLossOnBoostItem()
{
    if (myPet.hairStage < MAX_HAIR_STAGE)
    {
        myPet.hairStage = min(MAX_HAIR_STAGE, myPet.hairStage + 1);
    }
}

// 套用 Steroid / Test（需達 Stage 3）：
inline bool applyEnhancerItemEffect(bool isTest)
{
    if (!canUseEnhancer(myPet.stage) || myPet.isDead)
    {
        return false;
    }

    int evoBoost = isTest ? 45 : 35;
    addEvolutionPoints(evoBoost);

    int fatigueGain = isTest ? 32 : 25;
    myPet.fatigue = constrain(myPet.fatigue + fatigueGain, 0, 100);

    advanceHairLossOnBoostItem();
    return true;
}

// 啟動 15 分鐘 Nap 計時
inline void startNapSession(unsigned long nowMs = millis())
{
    myPet.isNapping = true;
    myPet.napStartMs = nowMs;
}

// 取得剩餘 Nap 毫秒數（已結束則回傳 0）
inline unsigned long getNapRemainingMs(unsigned long nowMs = millis())
{
    if (!myPet.isNapping)
    {
        return 0;
    }
    unsigned long elapsed = nowMs - myPet.napStartMs;
    if (elapsed >= NAP_DURATION_MS)
    {
        return 0;
    }
    return NAP_DURATION_MS - elapsed;
}

// 檢查目前是否仍在 15 分鐘 Nap 期間（若逾時會自動結算並回傳 false）
inline bool isNappingActive(unsigned long nowMs = millis())
{
    if (!myPet.isNapping)
    {
        return false;
    }
    if ((nowMs - myPet.napStartMs) >= NAP_DURATION_MS)
    {
        myPet.isNapping = false;
        myPet.fatigue = max(0, myPet.fatigue - 20);
        myPet.happiness = min(100, myPet.happiness + 8);
        return false;
    }
    return true;
}

// 15 分鐘內被喚醒（Weak Mon）時：若仍在 15 分鐘內，維持 Napping 狀態
inline bool resolveWakeMonDuringNap(unsigned long nowMs = millis())
{
    return isNappingActive(nowMs);
}

// 重設生存累計計時器（例如餵食恢復飢餓、午睡恢復疲勞或建立新寵物時）
inline void resetSurvivalTimers(bool resetStarve = true, bool resetExhaust = true)
{
    if (resetStarve)
        myPet.starveAccumMs = 0;
    if (resetExhaust)
        myPet.exhaustAccumMs = 0;
}

// 推進生存累計計時器：
// 回傳值：0 = 無變化, 1 = 退一 Stage, 2 = 死亡
inline int stepSurvivalTimers(unsigned long dtMs, int &outReason)
{
    outReason = DEATH_NONE;
    if (!myPet.initialized || myPet.isDead)
    {
        return 0;
    }

    if (myPet.hunger > STARVE_HUNGER_THRESHOLD)
    {
        myPet.starveAccumMs = 0;
    }
    else
    {
        myPet.starveAccumMs += dtMs;
    }

    if (myPet.fatigue < EXHAUST_FATIGUE_THRESHOLD)
    {
        myPet.exhaustAccumMs = 0;
    }
    else
    {
        myPet.exhaustAccumMs += dtMs;
    }

    int resultStatus = 0;

    while (myPet.starveAccumMs >= SURVIVAL_STEP_MS && !myPet.isDead)
    {
        myPet.starveAccumMs -= SURVIVAL_STEP_MS;
        outReason = DEATH_STARVED;

        if (myPet.stage > 0)
        {
            myPet.stage--;
            myPet.evoPoints = 0;
            resultStatus = max(resultStatus, 1);
        }
        else
        {
            myPet.isDead = true;
            myPet.deathReason = DEATH_STARVED;
            myPet.isNapping = false;
            myPet.starveAccumMs = 0;
            myPet.exhaustAccumMs = 0;
            return 2;
        }
    }

    while (myPet.exhaustAccumMs >= SURVIVAL_STEP_MS && !myPet.isDead)
    {
        myPet.exhaustAccumMs -= SURVIVAL_STEP_MS;
        outReason = DEATH_EXHAUSTED;

        if (myPet.stage > 0)
        {
            myPet.stage--;
            myPet.evoPoints = 0;
            resultStatus = max(resultStatus, 1);
        }
        else
        {
            myPet.isDead = true;
            myPet.deathReason = DEATH_EXHAUSTED;
            myPet.isNapping = false;
            myPet.starveAccumMs = 0;
            myPet.exhaustAccumMs = 0;
            return 2;
        }
    }

    return resultStatus;
}