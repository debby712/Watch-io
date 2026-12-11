#include <Arduino.h>
#include <WiFi.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <sys/time.h>
#include <time.h>
#include <math.h>
#include <lvgl.h>

extern "C"
{
#include "ui/ui.h"
  extern lv_obj_t *ui_WatchScreen;
  extern lv_obj_t *ui_BgPetScreen;
  extern lv_obj_t *ui_MainBg;
}

#ifndef TEST_ITEM_ID
#define TEST_ITEM_ID 10
#endif

#ifndef HAIR_TONIC_ITEM_ID
#define HAIR_TONIC_ITEM_ID 11
#endif

// ==========================================
// 0. Wi-Fi、NTP 與時間設定
// ==========================================
static const char *WIFI_SSID = "AP_Clinicone";
static const char *WIFI_PASSWORD = "26259622";
static const long TZ_OFFSET_SEC = 8 * 3600; // UTC+8

String wifiStatusMsg = "WIFI: READY";
bool timeSynced = false;
bool wifiSyncBusy = false;

// ==========================================
// 1. LovyanGFX 硬體驅動設定 (Waveshare 1.69")
// ==========================================
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7789 _panel_instance;
  lgfx::Bus_SPI _bus_instance;
  lgfx::Light_PWM _light_instance;
  lgfx::Touch_CST816S _touch_instance;

public:
  LGFX(void)
  {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = true;
      cfg.use_lock = true;
      cfg.dma_channel = -1;
      cfg.pin_sclk = 6;
      cfg.pin_mosi = 7;
      cfg.pin_miso = -1;
      cfg.pin_dc = 4;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs = 5;
      cfg.pin_rst = 8;
      cfg.pin_busy = -1;
      cfg.memory_width = 240;
      cfg.memory_height = 280;
      cfg.panel_width = 240;
      cfg.panel_height = 280;
      cfg.offset_x = 0;
      cfg.offset_y = 20;
      cfg.offset_rotation = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = true;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl = 15;
      cfg.invert = false;
      cfg.freq = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    {
      auto cfg = _touch_instance.config();
      cfg.x_min = 0;
      cfg.x_max = 239;
      cfg.y_min = 0;
      cfg.y_max = 279;
      cfg.pin_int = 14;
      cfg.pin_rst = 13;
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      cfg.i2c_port = 0;
      cfg.i2c_addr = 0x15;
      cfg.pin_sda = 11;
      cfg.pin_scl = 10;
      cfg.freq = 400000;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
    setPanel(&_panel_instance);
  }
};

LGFX tft;
LGFX_Sprite canvas(&tft);
Preferences prefs;

// ==========================================
// 2. 頁面狀態、背景陣列與共用全域變數
// ==========================================
enum ScreenState
{
  STATE_SELECT,
  STATE_RESET_GREETING,
  STATE_RENAME,
  STATE_LV_UI,
  STATE_MAIN,
  STATE_STATS,
  STATE_ACTIONS,
  STATE_EARN_SELECT,
  STATE_EARN,
  STATE_MTR_GAME,
  STATE_SHAKE_GAME,
  STATE_BENCH_GAME,
  STATE_FEED_SELECT,      // feed
  STATE_ITEM_SELECT,      // shop
  STATE_PLAY_ITEM_SELECT, // workout
  STATE_PET_INFO,
  STATE_SETTINGS,
  STATE_VISIT,
  STATE_SET_TIME,
  STATE_DEAD
};
ScreenState currentState = STATE_SELECT;

#include "bg_morning.h"
#include "bg_night.h"
#include "bg_menu.h"
#include "bg_watch.h"

// ==========================================
// 統一垂直捲動列表參數
// ==========================================
const int OUTER_PAD_X = 16;
const int OUTER_PAD_TOP = 14;
const int OUTER_PAD_BOTTOM = 266;

const int MENU_LIST_TOP = 46;
const int MENU_LIST_BOTTOM = 218;
const int MENU_LIST_H = MENU_LIST_BOTTOM - MENU_LIST_TOP;
const int MENU_ITEM_H = 44;
const int MENU_ITEM_GAP = 7;
const int MENU_ITEM_STEP = MENU_ITEM_H + MENU_ITEM_GAP;

int menuScrollY = 0;
bool menuDragging = false;
int menuDragStartY = 0;
int menuDragStartScrollY = 0;
bool menuDidDrag = false;

int getMaxMenuScrollY(int itemCount)
{
  if (itemCount <= 0)
    return 0;
  int totalH = itemCount * MENU_ITEM_STEP - MENU_ITEM_GAP;
  return max(0, totalH - MENU_LIST_H);
}

void drawMenuScrollBar(int itemCount)
{
  int maxScroll = getMaxMenuScrollY(itemCount);
  if (maxScroll <= 0)
    return;

  int trackX = 220;
  int trackY = MENU_LIST_TOP + 2;
  int trackH = MENU_LIST_H - 4;
  int thumbH = max(20, (trackH * MENU_LIST_H) / (maxScroll + MENU_LIST_H));
  int thumbY = trackY + ((trackH - thumbH) * menuScrollY) / maxScroll;

  canvas.fillRoundRect(trackX, trackY, 4, trackH, 2, tft.color565(28, 36, 50));
  canvas.fillRoundRect(trackX, thumbY, 4, thumbH, 2, TFT_CYAN);
}

#include "sprites.h"
#include "evolution.h"
#include "ui_cards.h"
#include "reset_anim.h"
#include "animations.h"
#include "earn_game.h"
#include "wake_gift.h"
#include "buy_anim.h"
#include "mtr_game.h"
#include "shake_protein.h"
#include "pr_bench_rush.h"
PetData myPet;
PetData friendPet;
bool friendFound = false;
unsigned long lastFriendSeen = 0;
bool confirmResetPet = false;

int selectedFoodType = 0;
int activePlayItem = 0;
int lastBoughtSlotIdx = -1;
unsigned long lastBoughtAnimMs = 0;

const unsigned long IDLE_TIMEOUT_MS = 60000;
unsigned long lastActivityTime = 0;
bool isSleeping = false;
unsigned long wakeIgnoreTouchUntil = 0;

unsigned long lastHungerDecayTime = 0;
unsigned long lastHappyDecayTime = 0;
unsigned long lastFatigueUpdateTime = 0;
unsigned long lastStageCheckTime = 0;
unsigned long elapsedStageMs = 0;
unsigned long lastAnimTime = 0;
unsigned long lastLvTickTime = 0;
unsigned long actionEndTime = 0;
String currentAction = "IDLE";
int animFrame = 0;
int petDistance = 0;

uint16_t touchStartX = 0, touchStartY = 0;
uint16_t lastTouchX = 0, lastTouchY = 0;
bool wasTouching = false;
bool swipeHandled = false;

int nameCharIdx = 0;
const char nameCharset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";

static bool mainScreenDirty = true;
static const uint16_t *lastRenderedBg = nullptr;
static int lastRenderedAnimFrame = -1;
static String lastRenderedAction = "";
static int lastRenderedHunger = -1;
static int lastRenderedHappy = -1;
static int lastRenderedFatigue = -1;
static int lastRenderedCoins = -1;
static int lastRenderedStage = -1;
static int lastRenderedEvoPoints = -1;
static int lastRenderedSteroidQty = -1;
static int lastRenderedHairTonicQty = -1;
static int lastRenderedHairStage = -1;
static bool lastRenderedWakeGift = false;
static bool lastRenderedNapActive = false;

static const int NAV_BTN_Y = 232;
static const int NAV_BTN_H = 36;
static const int NAV_LEFT_X = 12;
static const int NAV_RIGHT_X = 148;
static const int NAV_BTN_W = 80;

// ==========================================
// 3. 函式原型宣告
// ==========================================
bool readCurrentLocalTime(int &hh, int &mm, int &ss, int &day, unsigned long now);
const uint16_t *getBackgroundForHour(int hh);
void syncTimeByWiFi();
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p);
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data);
void pumpLVGLTicks();
void initSquareLineUI();
void renderWatchFacePage();
void markMainScreenDirty();
void renderPetOnSquareLineScreen();
const char *getItemName(int itemId);
int getItemCost(int itemId);
int getWorkoutEvoGain(int itemId);
bool hasItemInBag(int itemId);
bool addItemToBag(int itemId);
int countBagItems();
bool useSteroidItem();
bool useTestItem();
bool useHairTonicItem();
const char *getFoodName(int foodId);
int getFoodCost(int foodId);
int getFoodHungerGain(int foodId);
int getFoodHappyGain(int foodId);
void startPlayOrWorkout(int itemId);
void startNapAction();
void triggerWeakMonWake();
void savePet();
void loadPet();
void enterSleepMode();
void wakeUpFromSleep();
void resetMenuScroll();
void drawBottomNavButtons(bool showLeft, const char *leftLabel, bool showRight, const char *rightLabel);
bool handleBottomNavTouch(uint16_t tx, uint16_t ty);
void renderStatsPage();
void renderActionsPage();
void renderEarnSelectPage();
void renderPetInfoPage();
void renderSettingsPage();
void renderDeadPage();
void renderUI();
void handleSettingsTouch(uint16_t tx, uint16_t ty, bool isNewPress);
void handleScrollableItemClick(int hitIdx);
void handleTouch();

// ==========================================
// 4. 時間與 Wi-Fi NTP 邏輯
// ==========================================
bool readCurrentLocalTime(int &hh, int &mm, int &ss, int &day, unsigned long now)
{
  if (timeSynced)
  {
    time_t tNow = time(nullptr);
    struct tm timeinfo;
    if (localtime_r(&tNow, &timeinfo) != nullptr && timeinfo.tm_year > (2020 - 1900))
    {
      hh = timeinfo.tm_hour;
      mm = timeinfo.tm_min;
      ss = timeinfo.tm_sec;
      day = timeinfo.tm_mday;
      return true;
    }
  }

  unsigned long totalSec = now / 1000;
  hh = (12 + (totalSec / 3600)) % 24;
  mm = (totalSec / 60) % 60;
  ss = totalSec % 60;
  day = 0;
  return false;
}

const uint16_t *getBackgroundForHour(int hh)
{
  if (hh >= 7 && hh < 17)
  {
    return bgMorning240x280;
  }
  return bgNight240x280;
}

void syncTimeByWiFi()
{
  if (wifiSyncBusy)
    return;
  wifiSyncBusy = true;
  wifiStatusMsg = "WIFI: CONNECTING...";
  if (currentState == STATE_SETTINGS)
  {
    renderSettingsPage();
    canvas.pushSprite(0, 0);
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long tStart = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - tStart < 10000))
  {
    delay(250);
  }

  if (WiFi.status() != WL_CONNECTED)
  {
    wifiStatusMsg = "WIFI: FAILED";
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    wifiSyncBusy = false;
    return;
  }

  wifiStatusMsg = "NTP: SYNCING...";
  if (currentState == STATE_SETTINGS)
  {
    renderSettingsPage();
    canvas.pushSprite(0, 0);
  }

  configTime(TZ_OFFSET_SEC, 0, "pool.ntp.org", "time.google.com");

  struct tm timeinfo;
  bool synced = false;
  unsigned long ntpStart = millis();
  while (millis() - ntpStart < 8000)
  {
    if (getLocalTime(&timeinfo, 250) && timeinfo.tm_year > (2020 - 1900))
    {
      synced = true;
      break;
    }
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  if (synced)
  {
    timeSynced = true;
    char buf[24];
    snprintf(buf, sizeof(buf), "NTP OK %02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
    wifiStatusMsg = String(buf);
    markMainScreenDirty();
  }
  else
  {
    wifiStatusMsg = "NTP: TIMEOUT";
  }

  wifiSyncBusy = false;
}

// ==========================================
// 4b. 純本機日期/時間設定與 NVS 持久化
// ==========================================
struct ManualClockEdit
{
  int year = 2026;
  int month = 12;
  int day = 11;
  int hour = 12;
  int minute = 0;
  int fieldIdx = 0; // 0:YEAR, 1:MONTH, 2:DAY, 3:HOUR, 4:MIN
};

static ManualClockEdit g_clockEdit;
static String clockStatusMsg = "LOCAL CLOCK READY";

static int getDaysInMonthLocal(int year, int month)
{
  if (month == 2)
  {
    bool leap = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
    return leap ? 29 : 28;
  }
  if (month == 4 || month == 6 || month == 9 || month == 11)
    return 30;
  return 31;
}

static void clampManualClockFields(ManualClockEdit &ed)
{
  ed.year = constrain(ed.year, 2024, 2099);
  ed.month = constrain(ed.month, 1, 12);
  int maxD = getDaysInMonthLocal(ed.year, ed.month);
  ed.day = constrain(ed.day, 1, maxD);
  ed.hour = constrain(ed.hour, 0, 23);
  ed.minute = constrain(ed.minute, 0, 59);
  ed.fieldIdx = (ed.fieldIdx % 5 + 5) % 5;
}

void saveClockEpochToNvs(time_t epochSec)
{
  if (epochSec <= 1700000000)
    return;
  Preferences p;
  p.begin("watch_clock", false);
  p.putBool("synced", true);
  p.putULong64("epoch", (uint64_t)epochSec);
  p.end();
}

void restoreSavedClock()
{
  setenv("TZ", "HKT-8", 1);
  tzset();

  Preferences p;
  p.begin("watch_clock", true);
  bool savedOk = p.getBool("synced", false);
  uint64_t savedEpoch = p.getULong64("epoch", 0);
  p.end();

  if (savedOk && savedEpoch > 1700000000ULL)
  {
    struct timeval tv;
    tv.tv_sec = (time_t)savedEpoch;
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);
    timeSynced = true;

    struct tm tInfo;
    localtime_r(&tv.tv_sec, &tInfo);
    char buf[28];
    snprintf(buf, sizeof(buf), "SAVED %02d:%02d", tInfo.tm_hour, tInfo.tm_min);
    clockStatusMsg = String(buf);
    markMainScreenDirty();
  }
  else
  {
    timeSynced = false;
    clockStatusMsg = "NOT SET (DEFAULT)";
  }
}

void applyAndSaveManualClock(const ManualClockEdit &ed)
{
  ManualClockEdit c = ed;
  clampManualClockFields(c);

  setenv("TZ", "HKT-8", 1);
  tzset();

  struct tm tmLocal = {0};
  tmLocal.tm_year = c.year - 1900;
  tmLocal.tm_mon = c.month - 1;
  tmLocal.tm_mday = c.day;
  tmLocal.tm_hour = c.hour;
  tmLocal.tm_min = c.minute;
  tmLocal.tm_sec = 0;
  tmLocal.tm_isdst = 0;

  time_t ep = mktime(&tmLocal);
  if (ep <= 1700000000)
    return;

  struct timeval tv;
  tv.tv_sec = ep;
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);

  timeSynced = true;
  saveClockEpochToNvs(ep);

  char buf[28];
  snprintf(buf, sizeof(buf), "SET %02d:%02d SAVED", c.hour, c.minute);
  clockStatusMsg = String(buf);
  markMainScreenDirty();
}

void openSetTimePage()
{
  int hh = 12, mm = 0, ss = 0, day = 11;
  if (timeSynced)
  {
    time_t nowSec = time(nullptr);
    struct tm tInfo;
    if (localtime_r(&nowSec, &tInfo) != nullptr && tInfo.tm_year > (2020 - 1900))
    {
      g_clockEdit.year = tInfo.tm_year + 1900;
      g_clockEdit.month = tInfo.tm_mon + 1;
      g_clockEdit.day = tInfo.tm_mday;
      g_clockEdit.hour = tInfo.tm_hour;
      g_clockEdit.minute = tInfo.tm_min;
      g_clockEdit.fieldIdx = 0;
      clampManualClockFields(g_clockEdit);
      return;
    }
  }
  (void)hh;
  (void)mm;
  (void)ss;
  (void)day;
  g_clockEdit.year = 2026;
  g_clockEdit.month = 12;
  g_clockEdit.day = 11;
  g_clockEdit.hour = 12;
  g_clockEdit.minute = 0;
  g_clockEdit.fieldIdx = 0;
}

void renderSetTimePage()
{
  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  uint16_t cardBg = tft.color565(248, 250, 252);
  uint16_t navyBorder = tft.color565(34, 76, 146);
  uint16_t activeFill = tft.color565(34, 76, 146);
  uint16_t softTint = tft.color565(226, 236, 248);

  canvas.fillRoundRect(16, 14, 208, 56, 10, cardBg);
  canvas.drawRoundRect(16, 14, 208, 56, 10, navyBorder);

  canvas.setTextSize(1);
  canvas.setTextColor(navyBorder);
  canvas.setCursor(26, 22);
  canvas.printf("EDITING: %s",
                (g_clockEdit.fieldIdx == 0) ? "YEAR" :
                (g_clockEdit.fieldIdx == 1) ? "MONTH" :
                (g_clockEdit.fieldIdx == 2) ? "DAY" :
                (g_clockEdit.fieldIdx == 3) ? "HOUR" : "MINUTE");

  canvas.setTextSize(2);
  canvas.setTextColor(TFT_BLACK);
  canvas.setCursor(26, 36);
  canvas.printf("%04d-%02d-%02d", g_clockEdit.year, g_clockEdit.month, g_clockEdit.day);
  canvas.setCursor(156, 36);
  canvas.printf("%02d:%02d", g_clockEdit.hour, g_clockEdit.minute);

  const char *dateLabels[3] = {"YEAR", "MONTH", "DAY"};
  int dateVals[3] = {g_clockEdit.year, g_clockEdit.month, g_clockEdit.day};
  for (int i = 0; i < 3; i++)
  {
    int w = (i == 0) ? 74 : 64;
    int x = (i == 0) ? 16 : (i == 1) ? 94 : 162;
    bool sel = (g_clockEdit.fieldIdx == i);

    canvas.fillRoundRect(x, 78, w, 34, 8, sel ? activeFill : cardBg);
    canvas.drawRoundRect(x, 78, w, 34, 8, sel ? TFT_CYAN : navyBorder);
    canvas.setTextSize(1);
    canvas.setTextColor(sel ? TFT_WHITE : navyBorder);
    canvas.setCursor(x + 8, 83);
    canvas.print(dateLabels[i]);

    canvas.setTextColor(sel ? TFT_CYAN : TFT_BLACK);
    canvas.setCursor(x + 8, 96);
    if (i == 0)
      canvas.printf("%04d", dateVals[i]);
    else
      canvas.printf("%02d", dateVals[i]);
  }

  const char *timeLabels[2] = {"HOUR", "MINUTE"};
  int timeVals[2] = {g_clockEdit.hour, g_clockEdit.minute};
  for (int i = 0; i < 2; i++)
  {
    int fieldIndex = 3 + i;
    int x = 16 + i * 106;
    int w = 102;
    bool sel = (g_clockEdit.fieldIdx == fieldIndex);

    canvas.fillRoundRect(x, 118, w, 34, 8, sel ? activeFill : cardBg);
    canvas.drawRoundRect(x, 118, w, 34, 8, sel ? TFT_CYAN : navyBorder);
    canvas.setTextSize(1);
    canvas.setTextColor(sel ? TFT_WHITE : navyBorder);
    canvas.setCursor(x + 10, 123);
    canvas.print(timeLabels[i]);

    canvas.setTextSize(2);
    canvas.setTextColor(sel ? TFT_CYAN : TFT_BLACK);
    canvas.setCursor(x + 52, 127);
    canvas.printf("%02d", timeVals[i]);
  }

  canvas.fillRoundRect(16, 160, 100, 46, 10, softTint);
  canvas.drawRoundRect(16, 160, 100, 46, 10, navyBorder);
  canvas.setTextSize(3);
  canvas.setTextColor(TFT_BLACK);
  canvas.setCursor(56, 172);
  canvas.print("-");

  canvas.fillRoundRect(124, 160, 100, 46, 10, softTint);
  canvas.drawRoundRect(124, 160, 100, 46, 10, navyBorder);
  canvas.setTextSize(3);
  canvas.setTextColor(TFT_BLACK);
  canvas.setCursor(164, 172);
  canvas.print("+");

  canvas.fillRoundRect(16, 216, 100, 40, 10, tft.color565(25, 145, 85));
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(38, 229);
  canvas.print("SAVE");

  canvas.fillRoundRect(124, 216, 100, 40, 10, tft.color565(42, 54, 76));
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(146, 229);
  canvas.print("BACK");

  canvas.setTextSize(1);
}

void handleSetTimeTouch(uint16_t tx, uint16_t ty, bool isNewPress)
{
  if (!isNewPress)
    return;

  if (ty >= 78 && ty <= 112)
  {
    if (tx >= 16 && tx <= 90)
      g_clockEdit.fieldIdx = 0;
    else if (tx >= 94 && tx <= 158)
      g_clockEdit.fieldIdx = 1;
    else if (tx >= 162 && tx <= 226)
      g_clockEdit.fieldIdx = 2;
    return;
  }

  if (ty >= 118 && ty <= 152)
  {
    if (tx >= 16 && tx <= 118)
      g_clockEdit.fieldIdx = 3;
    else if (tx >= 122 && tx <= 224)
      g_clockEdit.fieldIdx = 4;
    return;
  }

  int delta = 0;
  if (ty >= 160 && ty <= 206)
  {
    if (tx >= 16 && tx <= 116)
      delta = -1;
    else if (tx >= 124 && tx <= 224)
      delta = 1;
  }

  if (delta != 0)
  {
    switch (g_clockEdit.fieldIdx)
    {
    case 0:
      g_clockEdit.year += delta;
      break;
    case 1:
      g_clockEdit.month += delta;
      break;
    case 2:
      g_clockEdit.day += delta;
      break;
    case 3:
      g_clockEdit.hour += delta;
      break;
    case 4:
      g_clockEdit.minute += delta;
      break;
    default:
      break;
    }
    clampManualClockFields(g_clockEdit);
    return;
  }

  if (ty >= 216 && ty <= 256)
  {
    if (tx >= 16 && tx <= 116)
    {
      applyAndSaveManualClock(g_clockEdit);
      currentState = STATE_SETTINGS;
      return;
    }
    if (tx >= 124 && tx <= 224)
    {
      currentState = STATE_SETTINGS;
      return;
    }
  }
}

// ==========================================
// 5. 錶面與主畫面渲染
// ==========================================
static const uint16_t LV_BUF_PIXELS = 240 * 40;
static lv_color_t lv_buf_1[LV_BUF_PIXELS];

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);

  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.writePixels((uint16_t *)color_p, w * h, false);
  tft.endWrite();

  lv_disp_flush_ready(disp);
}

void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)
{
  (void)indev_driver;
  data->state = LV_INDEV_STATE_REL;
}

void pumpLVGLTicks()
{
  unsigned long now = millis();
  if (lastLvTickTime == 0)
    lastLvTickTime = now;
  uint32_t elapsed = now - lastLvTickTime;
  if (elapsed > 0)
  {
    lv_tick_inc(elapsed);
    lastLvTickTime = now;
  }
}

static void ptRot(int cx, int cy, float rad, float along, float perp, int &outX, int &outY)
{
  float sinA = sinf(rad);
  float cosA = cosf(rad);
  outX = cx + (int)lroundf(sinA * along + cosA * perp);
  outY = cy - (int)lroundf(cosA * along - sinA * perp);
}

static void drawHydroHourHand(int cx, int cy, float angleDeg)
{
  float rad = angleDeg * 0.01745329f;
  uint16_t bezelCol = tft.color565(215, 224, 234);
  uint16_t lumeCol = tft.color565(245, 252, 255);

  int bx0, by0, bx1, by1, bx2, by2, bx3, by3, bx4, by4, bx5, by5, bx6, by6;
  ptRot(cx, cy, rad, -12.0f, -2.5f, bx0, by0);
  ptRot(cx, cy, rad, 18.0f, -2.5f, bx1, by1);
  ptRot(cx, cy, rad, 27.0f, -7.5f, bx2, by2);
  ptRot(cx, cy, rad, 47.0f, 0.0f, bx3, by3);
  ptRot(cx, cy, rad, 27.0f, 7.5f, bx4, by4);
  ptRot(cx, cy, rad, 18.0f, 2.5f, bx5, by5);
  ptRot(cx, cy, rad, -12.0f, 2.5f, bx6, by6);

  canvas.fillTriangle(bx0, by0, bx1, by1, bx5, by5, bezelCol);
  canvas.fillTriangle(bx0, by0, bx5, by5, bx6, by6, bezelCol);
  canvas.fillTriangle(bx1, by1, bx2, by2, bx3, by3, bezelCol);
  canvas.fillTriangle(bx1, by1, bx3, by3, bx4, by4, bezelCol);
  canvas.fillTriangle(bx1, by1, bx4, by4, bx5, by5, bezelCol);

  int lx0, ly0, lx1, ly1, lx2, ly2, lx3, ly3;
  ptRot(cx, cy, rad, 20.5f, 0.0f, lx0, ly0);
  ptRot(cx, cy, rad, 27.0f, -4.5f, lx1, ly1);
  ptRot(cx, cy, rad, 43.0f, 0.0f, lx2, ly2);
  ptRot(cx, cy, rad, 27.0f, 4.5f, lx3, ly3);

  canvas.fillTriangle(lx0, ly0, lx1, ly1, lx2, ly2, lumeCol);
  canvas.fillTriangle(lx0, ly0, lx2, ly2, lx3, ly3, lumeCol);
}

static void drawHydroMinuteHand(int cx, int cy, float angleDeg)
{
  float rad = angleDeg * 0.01745329f;
  uint16_t bezelCol = tft.color565(220, 228, 238);
  uint16_t lumeCol = tft.color565(245, 252, 255);

  int bx0, by0, bx1, by1, bx2, by2, bx3, by3;
  ptRot(cx, cy, rad, -14.0f, -2.2f, bx0, by0);
  ptRot(cx, cy, rad, 64.0f, -2.6f, bx1, by1);
  ptRot(cx, cy, rad, 74.0f, 0.0f, bx2, by2);
  ptRot(cx, cy, rad, 64.0f, 2.6f, bx3, by3);

  canvas.fillTriangle(bx0, by0, bx1, by1, bx3, by3, bezelCol);
  canvas.fillTriangle(bx1, by1, bx2, by2, bx3, by3, bezelCol);

  int lx0, ly0, lx1, ly1, lx2, ly2, lx3, ly3;
  ptRot(cx, cy, rad, 14.0f, -1.2f, lx0, ly0);
  ptRot(cx, cy, rad, 62.0f, -1.3f, lx1, ly1);
  ptRot(cx, cy, rad, 69.0f, 0.0f, lx2, ly2);
  ptRot(cx, cy, rad, 62.0f, 1.3f, lx3, ly3);

  canvas.fillTriangle(lx0, ly0, lx1, ly1, lx3, ly3, lumeCol);
  canvas.fillTriangle(lx1, by1, lx2, by2, lx3, ly3, lumeCol);
}

static void drawHydroSecondHand(int cx, int cy, float angleDeg)
{
  float rad = angleDeg * 0.01745329f;
  uint16_t secCol = TFT_RED;
  uint16_t ringFill = tft.color565(245, 250, 255);

  int tailX, tailY, tipX, tipY, ringX, ringY;
  ptRot(cx, cy, rad, -18.0f, 0.0f, tailX, tailY);
  ptRot(cx, cy, rad, 86.0f, 0.0f, tipX, tipY);
  ptRot(cx, cy, rad, 58.0f, 0.0f, ringX, ringY);

  canvas.drawLine(tailX, tailY, tipX, tipY, secCol);
  canvas.fillCircle(ringX, ringY, 4, secCol);
  canvas.fillCircle(ringX, ringY, 2, ringFill);
}

void renderWatchFacePage()
{
  int hh = 12, mm = 0, ss = 0, day = 0;
  readCurrentLocalTime(hh, mm, ss, day, millis());

  canvas.pushImage(0, 0, 240, 280, bgWatch240x280);

  const int cx = 120;
  const int cy = 140;
  float hourAngle = ((hh % 12) + mm / 60.0f) * 30.0f;
  float minAngle = (mm + ss / 60.0f) * 6.0f;
  float secAngle = ss * 6.0f;

  char dayBuf[4];
  if (day > 0)
    snprintf(dayBuf, sizeof(dayBuf), "%02d", day);
  else
    snprintf(dayBuf, sizeof(dayBuf), "--");

  canvas.setTextSize(2);
  canvas.setTextColor(TFT_BLACK);
  canvas.setCursor(190, 133);
  canvas.print(dayBuf);

  drawHydroHourHand(cx, cy, hourAngle);
  drawHydroMinuteHand(cx, cy, minAngle);
  drawHydroSecondHand(cx, cy, secAngle);

  canvas.fillCircle(cx, cy, 5, tft.color565(215, 224, 234));
  canvas.fillCircle(cx, cy, 2, tft.color565(30, 36, 44));

  drawBottomNavButtons(false, nullptr, true, "MAIN >");
  canvas.pushSprite(0, 0);
}

void markMainScreenDirty()
{
  mainScreenDirty = true;
}

void renderPetOnSquareLineScreen()
{
  pumpLVGLTicks();

  unsigned long now = millis();
  bool napActive = isNappingActive(now);
  if (napActive && currentAction != "NAP")
  {
    currentAction = "NAP";
  }

  int hh = 12, mm = 0, ss = 0, day = 0;
  readCurrentLocalTime(hh, mm, ss, day, now);
  const uint16_t *bgPtr = getBackgroundForHour(hh);
  bool giftNow = isWakeGiftActive();

  bool stateChanged =
      mainScreenDirty ||
      (napActive != lastRenderedNapActive) ||
      napActive ||
      (bgPtr != lastRenderedBg) ||
      (animFrame != lastRenderedAnimFrame) ||
      (currentAction != lastRenderedAction) ||
      (currentAction == "TONIC") ||
      (myPet.hunger != lastRenderedHunger) ||
      (myPet.happiness != lastRenderedHappy) ||
      (myPet.fatigue != lastRenderedFatigue) ||
      (myPet.coins != lastRenderedCoins) ||
      (myPet.stage != lastRenderedStage) ||
      (myPet.evoPoints != lastRenderedEvoPoints) ||
      (myPet.steroidQty != lastRenderedSteroidQty) ||
      (myPet.hairTonicQty != lastRenderedHairTonicQty) ||
      (myPet.hairStage != lastRenderedHairStage) ||
      (giftNow != lastRenderedWakeGift);

  if (!stateChanged)
  {
    return;
  }

  if (napActive || currentAction == "NAP")
  {
    unsigned long remMs = getNapRemainingMs(now);
    drawNapScene(120, 168, animFrame, 1.15f, remMs);
  }
  else
  {
    canvas.pushImage(0, 0, 240, 280, bgPtr);
    drawPetCharacter(120, 172, myPet.type, currentAction, animFrame, 1.4f);
  }

  if (giftNow)
  {
    drawWakeGiftOverlay(156, 118, animFrame);
  }

  drawBottomNavButtons(true, "< CLOCK", true, "STATS >");
  canvas.pushSprite(0, 0);

  mainScreenDirty = false;
  lastRenderedNapActive = napActive;
  lastRenderedBg = bgPtr;
  lastRenderedAnimFrame = animFrame;
  lastRenderedAction = currentAction;
  lastRenderedHunger = myPet.hunger;
  lastRenderedHappy = myPet.happiness;
  lastRenderedFatigue = myPet.fatigue;
  lastRenderedCoins = myPet.coins;
  lastRenderedStage = myPet.stage;
  lastRenderedEvoPoints = myPet.evoPoints;
  lastRenderedSteroidQty = myPet.steroidQty;
  lastRenderedHairTonicQty = myPet.hairTonicQty;
  lastRenderedHairStage = myPet.hairStage;
  lastRenderedWakeGift = giftNow;
}

void initSquareLineUI()
{
  lv_init();

  static lv_disp_draw_buf_t draw_buf;
  lv_disp_draw_buf_init(&draw_buf, lv_buf_1, NULL, LV_BUF_PIXELS);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = 240;
  disp_drv.ver_res = 280;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  ui_init();
  lastLvTickTime = millis();
}

// ==========================================
// 6. 永久道具、一次性 Steroid / Test / Tonic、食物、午睡、存檔與休眠
// ==========================================
const char *getItemName(int itemId)
{
  switch (itemId)
  {
  case WORKOUT_DUMBBELL:
    return "DUMBBELL";
  case WORKOUT_KETTLEBELL:
    return "KETTLEBELL";
  case WORKOUT_BARBELL:
    return "BARBELL";
  case WORKOUT_TREADMILL:
    return "TREADMILL";
  case WORKOUT_BENCH:
    return "BENCH";
  case WORKOUT_HACK_SQUAT:
    return "HACK SQUAT";
  default:
    return "NONE";
  }
}

int getItemCost(int itemId)
{
  switch (itemId)
  {
  case WORKOUT_DUMBBELL:
    return 600;
  case WORKOUT_KETTLEBELL:
    return 800;
  case WORKOUT_BARBELL:
    return 1100;
  case WORKOUT_TREADMILL:
    return 1400;
  case WORKOUT_BENCH:
    return 1250;
  case WORKOUT_HACK_SQUAT:
    return 1500;
  default:
    return 0;
  }
}

int getWorkoutEvoGain(int itemId)
{
  switch (itemId)
  {
  case WORKOUT_DUMBBELL:
    return 9;
  case WORKOUT_KETTLEBELL:
    return 12;
  case WORKOUT_BARBELL:
    return 16;
  case WORKOUT_TREADMILL:
    return 21;
  case WORKOUT_BENCH:
    return 18;
  case WORKOUT_HACK_SQUAT:
    return 24;
  default:
    return 0;
  }
}

bool hasItemInBag(int itemId)
{
  if (itemId == STEROID_ITEM_ID)
    return myPet.steroidQty > 0;
  if (itemId == HAIR_TONIC_ITEM_ID)
    return myPet.hairTonicQty > 0;

  for (int i = 0; i < MAX_BAG_ITEMS; i++)
  {
    if (myPet.bagItems[i] == itemId)
      return true;
  }
  return false;
}

bool addItemToBag(int itemId)
{
  if (itemId == STEROID_ITEM_ID)
  {
    if (myPet.steroidQty >= 99)
      return false;
    myPet.steroidQty++;
    return true;
  }
  if (itemId == HAIR_TONIC_ITEM_ID)
  {
    if (myPet.hairTonicQty >= 99)
      return false;
    myPet.hairTonicQty++;
    return true;
  }

  if (hasItemInBag(itemId))
    return false;
  for (int i = 0; i < MAX_BAG_ITEMS; i++)
  {
    if (myPet.bagItems[i] == 0)
    {
      myPet.bagItems[i] = itemId;
      return true;
    }
  }
  return false;
}

int countBagItems()
{
  int cnt = 0;
  for (int i = 0; i < MAX_BAG_ITEMS; i++)
  {
    if (myPet.bagItems[i] > 0 && myPet.bagItems[i] != STEROID_ITEM_ID && myPet.bagItems[i] != HAIR_TONIC_ITEM_ID)
      cnt++;
  }
  return cnt;
}

bool useSteroidItem()
{
  if (!canUseEnhancer(myPet.stage))
    return false;
  if (!consumeAndUseSteroid())
    return false;

  applyEnhancerItemEffect(false);
  resetMenuScroll();
  markMainScreenDirty();
  savePet();
  currentState = STATE_MAIN;
  return true;
}

bool useTestItem()
{
  if (!canUseEnhancer(myPet.stage))
    return false;
  if (!consumeAndUseTestItem())
    return false;

  applyEnhancerItemEffect(true);
  resetMenuScroll();
  markMainScreenDirty();
  savePet();
  currentState = STATE_MAIN;
  return true;
}

bool useHairTonicItem()
{
  if (!consumeAndUseHairTonic())
    return false;

  resetMenuScroll();
  currentAction = "TONIC";
  actionEndTime = millis() + 1800;
  lastAnimTime = millis();
  animFrame = 0;
  markMainScreenDirty();
  savePet();
  currentState = STATE_MAIN;
  return true;
}

inline const char *getWorkoutName(int workoutId)
{
  switch (workoutId)
  {
  case WORKOUT_DUMBBELL:
    return "DUMBBELL";
  case WORKOUT_KETTLEBELL:
    return "KETTLEBELL";
  case WORKOUT_BARBELL:
    return "BARBELL";
  case WORKOUT_TREADMILL:
    return "TREADMILL";
  case WORKOUT_BENCH:
    return "BENCH";
  case WORKOUT_HACK_SQUAT:
    return "HACK SQUAT";
  default:
    return "NONE";
  }
}

const char *getFoodName(int foodId)
{
  switch (foodId)
  {
  case FOOD_SALMON:
    return "SALMON";
  case FOOD_MILK:
    return "MILK";
  case FOOD_PROTEIN:
    return "PROTEIN";
  case FOOD_STEAK:
    return "STEAK";
  case FOOD_CHICKEN:
    return "CHICKEN";
  case FOOD_BANANA:
    return "BANANA";
  case FOOD_BURGER:
    return "BURGER";
  case FOOD_TIRAMISU:
    return "TIRAMISU";
  case FOOD_FOIE_GRAS:
    return "FOIE GRAS";
  case FOOD_SUSHI:
    return "SUSHI";
  case FOOD_FANTA:
    return "FANTA";
  case FOOD_MILKSHAKE:
    return "MILKSHAKE";
  default:
    return "NONE";
  }
}

int getFoodCost(int foodId)
{
  switch (foodId)
  {
  case FOOD_SALMON:
    return 280;
  case FOOD_MILK:
    return 160;
  case FOOD_PROTEIN:
    return 180;
  case FOOD_STEAK:
    return 320;
  case FOOD_CHICKEN:
    return 220;
  case FOOD_BANANA:
    return 100;
  case FOOD_BURGER:
    return 240;
  case FOOD_TIRAMISU:
    return 260;
  case FOOD_FOIE_GRAS:
    return 400;
  case FOOD_SUSHI:
    return 290;
  case FOOD_FANTA:
    return 140;
  case FOOD_MILKSHAKE:
    return 210;
  default:
    return 0;
  }
}

int getFoodHungerGain(int foodId)
{
  switch (foodId)
  {
  case FOOD_SALMON:
    return 30;
  case FOOD_MILK:
    return 18;
  case FOOD_PROTEIN:
    return 18;
  case FOOD_STEAK:
    return 35;
  case FOOD_CHICKEN:
    return 28;
  case FOOD_BANANA:
    return 12;
  case FOOD_BURGER:
    return 28;
  case FOOD_TIRAMISU:
    return 16;
  case FOOD_FOIE_GRAS:
    return 32;
  case FOOD_SUSHI:
    return 24;
  case FOOD_FANTA:
    return 10;
  case FOOD_MILKSHAKE:
    return 18;
  default:
    return 0;
  }
}

int getFoodHappyGain(int foodId)
{
  switch (foodId)
  {
  case FOOD_SALMON:
    return 12;
  case FOOD_MILK:
    return 10;
  case FOOD_PROTEIN:
    return 8;
  case FOOD_STEAK:
    return 15;
  case FOOD_CHICKEN:
    return 8;
  case FOOD_BANANA:
    return 10;
  case FOOD_BURGER:
    return 12;
  case FOOD_TIRAMISU:
    return 18;
  case FOOD_FOIE_GRAS:
    return 20;
  case FOOD_SUSHI:
    return 14;
  case FOOD_FANTA:
    return 12;
  case FOOD_MILKSHAKE:
    return 15;
  default:
    return 0;
  }
}

void startPlayOrWorkout(int itemId)
{
  if (myPet.isDead)
    return;
  activePlayItem = itemId;
  myPet.happiness = min(100, myPet.happiness + (itemId > 0 ? 20 : 15));
  myPet.hunger = max(0, myPet.hunger - (itemId > 0 ? 8 : 5));
  myPet.fatigue = min(100, myPet.fatigue + (itemId > 0 ? 14 : 10));

  int evoGain = getWorkoutEvoGain(itemId);
  addEvolutionPoints(evoGain);

  currentAction = "PLAY";
  actionEndTime = millis() + 2600;
  lastAnimTime = millis();
  animFrame = 0;
  savePet();
  markMainScreenDirty();
  currentState = STATE_MAIN;
}

void startNapAction()
{
  if (myPet.isDead)
    return;
  unsigned long now = millis();
  activePlayItem = 0;
  startNapSession(now);
  myPet.fatigue = max(0, myPet.fatigue - 35);
  myPet.happiness = min(100, myPet.happiness + 6);
  myPet.hunger = max(0, myPet.hunger - 4);
  if (myPet.fatigue < EXHAUST_FATIGUE_THRESHOLD)
  {
    resetSurvivalTimers(false, true);
  }
  currentAction = "NAP";
  actionEndTime = now + NAP_DURATION_MS;
  lastAnimTime = now;
  lastFatigueUpdateTime = now;
  animFrame = 0;
  savePet();
  markMainScreenDirty();
  currentState = STATE_MAIN;
}

void triggerWeakMonWake()
{
  unsigned long now = millis();
  if (resolveWakeMonDuringNap(now))
  {
    currentAction = "NAP";
    actionEndTime = myPet.napStartMs + NAP_DURATION_MS;
  }
  else
  {
    currentAction = "IDLE";
    actionEndTime = 0;
  }
  markMainScreenDirty();
}

void savePet()
{
  prefs.begin("tamagotchi", false);
  prefs.putBool("init", true);
  prefs.putInt("type", myPet.type);
  prefs.putInt("variant", myPet.variant);
  prefs.putInt("stage", myPet.stage);
  prefs.putInt("evoPts", myPet.evoPoints);
  prefs.putString("name", myPet.name);
  prefs.putInt("hunger", myPet.hunger);
  prefs.putInt("happy", myPet.happiness);
  prefs.putInt("fatigue", myPet.fatigue);
  prefs.putInt("coins", myPet.coins);
  prefs.putInt("steroidQty", myPet.steroidQty);
  prefs.putInt("testQty", myPet.testQty);
  prefs.putInt("tonicQty", myPet.hairTonicQty);
  prefs.putInt("hairStage", myPet.hairStage);
  prefs.putBool("dead", myPet.isDead);
  prefs.putInt("deathRsn", myPet.deathReason);
  prefs.putULong("starveMs", myPet.starveAccumMs);
  prefs.putULong("exhaustMs", myPet.exhaustAccumMs);
  prefs.putBytes("bag", myPet.bagItems, sizeof(myPet.bagItems));
  prefs.putBytes("foods", myPet.foodQty, sizeof(myPet.foodQty));
  prefs.end();
  if (timeSynced)
    saveClockEpochToNvs(time(nullptr));
}

void loadPet()
{
  prefs.begin("tamagotchi", true);
  myPet.initialized = prefs.getBool("init", false);
  if (myPet.initialized)
  {
    myPet.type = prefs.getInt("type", 0);
    myPet.variant = prefs.getInt("variant", 0);
    myPet.stage = constrain(prefs.getInt("stage", 0), 0, MAX_STAGE);
    myPet.evoPoints = max(0, prefs.getInt("evoPts", 0));
    String n = prefs.getString("name", "MOCHI");
    strncpy(myPet.name, n.c_str(), sizeof(myPet.name));
    myPet.name[sizeof(myPet.name) - 1] = '\0';
    myPet.hunger = prefs.getInt("hunger", 80);
    myPet.happiness = prefs.getInt("happy", 80);
    myPet.fatigue = constrain(prefs.getInt("fatigue", 0), 0, 100);
    myPet.coins = prefs.getInt("coins", 2000);
    myPet.steroidQty = max(0, prefs.getInt("steroidQty", 0));
    myPet.testQty = max(0, prefs.getInt("testQty", 0));
    myPet.hairTonicQty = max(0, prefs.getInt("tonicQty", 0));
    myPet.hairStage = constrain(prefs.getInt("hairStage", HAIR_STAGE_FULL), HAIR_STAGE_FULL, MAX_HAIR_STAGE);
    myPet.isDead = prefs.getBool("dead", false);
    myPet.deathReason = prefs.getInt("deathRsn", DEATH_NONE);
    myPet.starveAccumMs = prefs.getULong("starveMs", 0);
    myPet.exhaustAccumMs = prefs.getULong("exhaustMs", 0);

    memset(myPet.bagItems, 0, sizeof(myPet.bagItems));
    if (prefs.isKey("bag"))
    {
      prefs.getBytes("bag", myPet.bagItems, sizeof(myPet.bagItems));
    }

    for (int i = 0; i < MAX_BAG_ITEMS; i++)
    {
      if (myPet.bagItems[i] == STEROID_ITEM_ID)
      {
        myPet.steroidQty = min(99, myPet.steroidQty + 1);
        myPet.bagItems[i] = 0;
      }
      else if (myPet.bagItems[i] == HAIR_TONIC_ITEM_ID)
      {
        myPet.hairTonicQty = min(99, myPet.hairTonicQty + 1);
        myPet.bagItems[i] = 0;
      }
    }

    memset(myPet.foodQty, 0, sizeof(myPet.foodQty));
    if (prefs.isKey("foods"))
    {
      size_t storedLen = prefs.getBytesLength("foods");
      prefs.getBytes("foods", myPet.foodQty, min(sizeof(myPet.foodQty), storedLen));
    }

    markMainScreenDirty();
    currentState = myPet.isDead ? STATE_DEAD : STATE_MAIN;
  }
  prefs.end();
}

void enterSleepMode()
{
  if (isSleeping)
    return;
  activePlayItem = 0;
  lastBoughtSlotIdx = -1;
  shakeGame.active = false;
  benchGame.active = false;
  menuDragging = false;
  menuDidDrag = false;
  savePet();
  isSleeping = true;
  confirmResetPet = false;
  if (!isNappingActive(millis()))
  {
    currentAction = "IDLE";
  }
  tft.setBrightness(0);
  esp_sleep_enable_timer_wakeup(200000);
  esp_light_sleep_start();
}

void wakeUpFromSleep()
{
  if (!isSleeping)
    return;
  unsigned long now = millis();
  isSleeping = false;
  lastActivityTime = now;
  lastStageCheckTime = now;
  lastFatigueUpdateTime = now;
  wakeIgnoreTouchUntil = now + 350;
  tft.setBrightness(200);
  lastLvTickTime = now;
  if (myPet.isDead)
  {
    currentState = STATE_DEAD;
    return;
  }
  if (isNappingActive(now))
  {
    currentAction = "NAP";
  }
  else
  {
    triggerWakeGift(now);
  }
  markMainScreenDirty();
}

// ==========================================
// 7. 捲動輔助、畫面渲染與第一層底部左右按鈕
// ==========================================
void resetMenuScroll()
{
  menuScrollY = 0;
  menuDragging = false;
  menuDidDrag = false;
}

void drawBottomNavButtons(bool showLeft, const char *leftLabel, bool showRight, const char *rightLabel)
{
  bool allowLeft = showLeft && (currentState != STATE_MAIN);
  bool allowRight = showRight && (currentState != STATE_ACTIONS);

  uint16_t btnFill = tft.color565(24, 32, 48);
  uint16_t btnBorder = tft.color565(120, 175, 225);

  canvas.setTextSize(1);
  if (allowLeft && leftLabel != nullptr)
  {
    canvas.fillRoundRect(NAV_LEFT_X, NAV_BTN_Y, NAV_BTN_W, NAV_BTN_H, 8, btnFill);
    canvas.drawRoundRect(NAV_LEFT_X, NAV_BTN_Y, NAV_BTN_W, NAV_BTN_H, 8, btnBorder);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(NAV_LEFT_X + 10, NAV_BTN_Y + 14);
    canvas.print(leftLabel);
  }

  if (allowRight && rightLabel != nullptr)
  {
    canvas.fillRoundRect(NAV_RIGHT_X, NAV_BTN_Y, NAV_BTN_W, NAV_BTN_H, 8, btnFill);
    canvas.drawRoundRect(NAV_RIGHT_X, NAV_BTN_Y, NAV_BTN_W, NAV_BTN_H, 8, btnBorder);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(NAV_RIGHT_X + 10, NAV_BTN_Y + 14);
    canvas.print(rightLabel);
  }
}

bool handleBottomNavTouch(uint16_t tx, uint16_t ty)
{
  if ((int)ty < NAV_BTN_Y || (int)ty > NAV_BTN_Y + NAV_BTN_H)
  {
    return false;
  }

  bool hitLeft = ((int)tx >= NAV_LEFT_X && (int)tx <= NAV_LEFT_X + NAV_BTN_W);
  bool hitRight = ((int)tx >= NAV_RIGHT_X && (int)tx <= NAV_RIGHT_X + NAV_BTN_W);

  if (!hitLeft && !hitRight)
  {
    return false;
  }

  if (currentState == STATE_LV_UI)
  {
    if (hitLeft || hitRight)
    {
      markMainScreenDirty();
      currentState = STATE_MAIN;
      return true;
    }
  }
  else if (currentState == STATE_MAIN)
  {
    if (hitRight)
    {
      currentState = STATE_STATS;
      petDistance = 0;
      return true;
    }
  }
  else if (currentState == STATE_STATS)
  {
    if (hitLeft)
    {
      markMainScreenDirty();
      currentState = STATE_MAIN;
      return true;
    }
    if (hitRight)
    {
      resetMenuScroll();
      currentState = STATE_ACTIONS;
      return true;
    }
  }
  else if (currentState == STATE_ACTIONS)
  {
    if (hitLeft)
    {
      resetMenuScroll();
      currentState = STATE_STATS;
      return true;
    }
  }

  return false;
}

static void drawPixelGrid11x11(int topLeftX, int topLeftY, int px, const char *rows[11],
                               uint16_t colA, uint16_t colB, uint16_t colC)
{
  uint16_t colDark = tft.color565(22, 18, 24);
  for (int r = 0; r < 11; r++)
  {
    const char *row = rows[r];
    for (int c = 0; c < 11; c++)
    {
      char ch = row[c];
      if (ch == '.')
        continue;

      uint16_t paint = TFT_WHITE;
      if (ch == 'K')
        paint = colDark;
      else if (ch == 'A')
        paint = colA;
      else if (ch == 'B')
        paint = colB;
      else if (ch == 'C')
        paint = colC;

      canvas.fillRect(topLeftX + c * px, topLeftY + r * px, px, px, paint);
    }
  }
}

static void drawPixelBurgerLogo(int cx, int cy)
{
  const int px = 2;
  static const char *burgerGrid[11] = {
      "..WWWWWWW..",
      ".WKKKKKKKW.",
      "WKKBBBBBBKW",
      "WKBBAAABBKW",
      "WKKAAAAAAKW",
      "WKKKKKKKKKW",
      "WKAAAAAAAAC",
      "WKKCCCCCCKW",
      "WKBCBCBCBCW",
      ".WKKKKKKKW.",
      "..WWWWWWW.."};
  drawPixelGrid11x11(cx - 11, cy - 11, px, burgerGrid,
                     tft.color565(240, 158, 52),
                     tft.color565(255, 226, 130),
                     tft.color565(126, 56, 28));
}

static void drawPixelBoltLogo(int cx, int cy)
{
  const int px = 2;
  static const char *boltGrid[11] = {
      ".....WWWW..",
      "....WKKKW..",
      "...WKKBBKW.",
      "..WKKBBBBKW",
      ".WKKBBBBKKW",
      "WKKKKKKKBBW",
      ".WWWWWWKKKW",
      ".....WKKAAW",
      "....WKKAAAW",
      "...WKKAAKW.",
      "...WWWWWW.."};
  drawPixelGrid11x11(cx - 11, cy - 11, px, boltGrid,
                     tft.color565(118, 204, 54),
                     tft.color565(198, 244, 126),
                     tft.color565(64, 134, 24));
}

static void drawPixelSmileLogo(int cx, int cy)
{
  const int px = 2;
  static const char *smileGrid[11] = {
      "..WWWWWWW..",
      ".WKKKKKKKW.",
      "WKBBBBAAAKW",
      "WKBKAAAAKAW",
      "WKBKAAAAKAW",
      "WKAAAAAAAAW",
      "WKWKAAAAKWK",
      "WKWKKAAKKWK",
      "WKAAAAAAAAW",
      ".WKKKKKKKW.",
      "..WWWWWWW.."};
  drawPixelGrid11x11(cx - 11, cy - 11, px, smileGrid,
                     tft.color565(246, 198, 42),
                     tft.color565(255, 238, 148),
                     tft.color565(178, 128, 18));
}

static void drawPixelStatBarRow(int y, int pct, int kind,
                                uint16_t fillCol, uint16_t hiCol, uint16_t loCol)
{
  int clamped = constrain(pct, 0, 100);
  const int logoCx = 29;
  const int logoCy = y + 15;
  const int barX = 48;
  const int barY = y + 3;
  const int barW = 176;
  const int barH = 24;
  const int outerR = 8;
  const int innerR = 5;

  canvas.fillRoundRect(barX, barY, barW, barH, outerR, tft.color565(196, 202, 210));
  canvas.fillRoundRect(barX + 1, barY + 1, barW - 2, barH - 2, outerR - 1, TFT_WHITE);
  canvas.fillRoundRect(barX + 4, barY + 4, barW - 8, barH - 8, innerR, tft.color565(16, 20, 26));

  int innerW = barW - 10;
  int fillW = (innerW * clamped) / 100;
  if (fillW > 0)
  {
    int fx = barX + 5;
    int fy = barY + 5;
    int fh = barH - 10;
    int fRadius = min(innerR - 1, max(2, fillW / 2));

    canvas.setClipRect(fx, fy, fillW, fh);
    canvas.fillRoundRect(fx, fy, innerW, fh, fRadius, fillCol);
    if (fillW > 3)
    {
      canvas.fillRect(fx, fy, fillW, 3, hiCol);
      canvas.fillRect(fx, fy + fh - 3, fillW, 3, loCol);
    }
    for (int gx = fx + 12; gx < fx + fillW - 2; gx += 12)
    {
      canvas.drawFastVLine(gx, fy, fh, tft.color565(28, 34, 42));
    }
    canvas.clearClipRect();
  }

  if (kind == 1)
    drawPixelBurgerLogo(logoCx, logoCy);
  else if (kind == 2)
    drawPixelBoltLogo(logoCx, logoCy);
  else
    drawPixelSmileLogo(logoCx, logoCy);
}

void renderStatsPage()
{
  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  const int padX = 16;
  const int innerW = 240 - padX * 2;
  uint16_t frameCyan = tft.color565(45, 210, 225);
  uint16_t innerDark = tft.color565(10, 24, 38);

  drawPixelStatBarRow(22, myPet.hunger, 1,
                      tft.color565(224, 72, 42),
                      tft.color565(252, 152, 114),
                      tft.color565(140, 32, 16));

  int energyPct = 100 - constrain(myPet.fatigue, 0, 100);
  drawPixelStatBarRow(74, energyPct, 2,
                      tft.color565(118, 198, 52),
                      tft.color565(188, 240, 132),
                      tft.color565(62, 126, 22));

  drawPixelStatBarRow(126, myPet.happiness, 3,
                      tft.color565(242, 196, 44),
                      tft.color565(255, 236, 138),
                      tft.color565(168, 122, 14));

  canvas.fillRoundRect(padX, 174, innerW, 44, 10, frameCyan);
  canvas.fillRoundRect(padX + 4, 178, innerW - 8, 36, 8, innerDark);
  canvas.setTextSize(3);
  canvas.setTextColor(frameCyan);
  canvas.setCursor(padX + 12, 185);
  canvas.printf("$%d", myPet.coins);

  drawBottomNavButtons(true, "< MAIN", true, "ACT >");
}

void renderActionsPage()
{
  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  const int itemCount = 8;
  const char *labels[itemCount] = {
      "FEED",
      (myPet.type == 2) ? "WORKOUT" : "PLAY",
      "NAP",
      "ITEM",
      "EARN",
      "VISIT",
      "PET INFO",
      "SETTING"};

  menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(itemCount));

  canvas.setClipRect(OUTER_PAD_X, MENU_LIST_TOP, 208, MENU_LIST_H + 3);
  for (int i = 0; i < itemCount; i++)
  {
    int iy = MENU_LIST_TOP + i * MENU_ITEM_STEP - menuScrollY;
    if (iy + MENU_ITEM_H + 3 < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM + 3)
      continue;

    drawPillMenuCard(OUTER_PAD_X + 2, iy, 196, MENU_ITEM_H, labels[i]);
  }
  canvas.clearClipRect();

  drawMenuScrollBar(itemCount);
  drawBottomNavButtons(true, "< STATS", true, "MAIN >");
}

void renderEarnSelectPage()
{
  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  const int itemCount = 4;
  const char *roleGameTitle = (myPet.type == 2) ? "LIFT RUSH" : "CATCH GAME";
  const char *labels[itemCount] = {
      roleGameTitle,
      "MTR RUSH",
      "SHAKE PRO",
      "PR BENCH"};

  menuScrollY = constrain(menuScrollY, 0, getMaxMenuScrollY(itemCount));

  canvas.setClipRect(OUTER_PAD_X, MENU_LIST_TOP, 208, MENU_LIST_H + 3);
  for (int i = 0; i < itemCount; i++)
  {
    int iy = MENU_LIST_TOP + i * MENU_ITEM_STEP - menuScrollY;
    if (iy + MENU_ITEM_H + 3 < MENU_LIST_TOP || iy > MENU_LIST_BOTTOM + 3)
      continue;

    drawPillMenuCard(OUTER_PAD_X + 2, iy, 196, MENU_ITEM_H, labels[i]);
  }
  canvas.clearClipRect();

  drawMenuScrollBar(itemCount);

  canvas.fillRoundRect(60, 224, 120, 38, 10, tft.color565(140, 45, 55));
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(92, 235);
  canvas.print("BACK");
}

void renderPetInfoPage()
{
  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  canvas.fillRoundRect(16, 36, 208, 60, 10, tft.color565(248, 250, 252));
  canvas.drawRoundRect(16, 36, 208, 60, 10, tft.color565(34, 76, 146));
  canvas.setTextSize(1);
  canvas.setTextColor(tft.color565(48, 92, 168));
  canvas.setCursor(26, 44);
  canvas.print("PET NAME");
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_BLACK);
  canvas.setCursor(26, 64);
  canvas.print(myPet.name);

  canvas.fillRoundRect(16, 106, 208, 98, 10, tft.color565(248, 250, 252));
  canvas.drawRoundRect(16, 106, 208, 98, 10, tft.color565(34, 76, 146));
  canvas.setTextSize(1);
  canvas.setTextColor(tft.color565(48, 92, 168));
  canvas.setCursor(26, 114);
  canvas.print("STAGE & WEIGHT");

  canvas.setTextSize(2);
  canvas.setTextColor(TFT_BLACK);
  canvas.setCursor(26, 132);
  canvas.printf("%s ", getStageLabel(myPet.type, myPet.stage));

  float weightKg = getPetWeightKg();
  canvas.setTextSize(2);
  canvas.setTextColor(tft.color565(34, 76, 146));
  canvas.setCursor(26, 164);
  canvas.printf("%.1fKG", weightKg);

  canvas.fillRoundRect(60, 222, 120, 38, 10, tft.color565(140, 45, 55));
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(92, 233);
  canvas.print("BACK");
  canvas.setTextSize(1);
}

void renderSettingsPage()
{
  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  const int pillX = OUTER_PAD_X + 2;
  const int pillW = 196;
  const int pill1Y = MENU_LIST_TOP;
  const int pill2Y = MENU_LIST_TOP + MENU_ITEM_STEP;

  drawPillMenuCard(pillX, pill1Y, pillW, MENU_ITEM_H, "SET TIME");

  const char *resetLabel = confirmResetPet ? "SURE? TAP AGAIN" : "RESET PET";
  drawPillMenuCard(pillX, pill2Y, pillW, MENU_ITEM_H, resetLabel);

  canvas.fillRoundRect(60, 216, 120, 38, 10, tft.color565(42, 54, 76));
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(92, 227);
  canvas.print("BACK");
}

void renderDeadPage()
{
  canvas.pushImage(0, 0, 240, 280, bgNight240x280);

  canvas.fillRoundRect(18, 48, 204, 136, 14, tft.color565(24, 28, 38));
  canvas.drawRoundRect(18, 48, 204, 136, 14, tft.color565(215, 65, 75));

  const char *headText = (myPet.deathReason == DEATH_EXHAUSTED) ? "BURNED OUT" : "STARVED OUT";
  const char *subText = (myPet.deathReason == DEATH_EXHAUSTED)
                            ? "No rest at Stage 0."
                            : "No food at Stage 0.";

  canvas.setTextSize(2);
  canvas.setTextColor(tft.color565(245, 95, 105));
  canvas.setCursor(38, 68);
  canvas.print(headText);

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(32, 106);
  canvas.printf("Name: %s", myPet.name);
  canvas.setCursor(32, 124);
  canvas.print(subText);
  canvas.setCursor(32, 142);
  canvas.print("Tap NEW PET to start over.");

  canvas.fillRoundRect(44, 204, 152, 42, 10, tft.color565(140, 45, 55));
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(66, 217);
  canvas.print("NEW PET");
  canvas.setTextSize(1);
}

void renderUI()
{
  if (myPet.isDead || currentState == STATE_DEAD)
  {
    currentState = STATE_DEAD;
    renderDeadPage();
    canvas.pushSprite(0, 0);
    return;
  }

  if (currentState == STATE_RESET_GREETING)
  {
    renderResetGreetingCardsPage();
    canvas.pushSprite(0, 0);
    return;
  }

  if (currentState == STATE_MAIN)
  {
    renderPetOnSquareLineScreen();
    return;
  }

  if (currentState == STATE_STATS)
  {
    renderStatsPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_ACTIONS)
  {
    renderActionsPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_EARN_SELECT)
  {
    renderEarnSelectPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_EARN)
  {
    renderEarnMiniGamePage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_MTR_GAME)
  {
    renderMtrAlightGame();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_SHAKE_GAME)
  {
    renderShakeProteinPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_BENCH_GAME)
  {
    renderPrBenchRushPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_FEED_SELECT)
  {
    renderFeedSelectPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_ITEM_SELECT)
  {
    renderItemSelectPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_PLAY_ITEM_SELECT)
  {
    renderPlayItemSelectPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_PET_INFO)
  {
    renderPetInfoPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_SETTINGS)
  {
    renderSettingsPage();
    canvas.pushSprite(0, 0);
    return;
  }
  if (currentState == STATE_SET_TIME)
  {
    renderSetTimePage();
    canvas.pushSprite(0, 0);
    return;
  }

  canvas.pushImage(0, 0, 240, 280, bgMenu240x280);

  if (currentState == STATE_RENAME)
  {
    for (int i = 0; i < 6; i++)
    {
      int cx = 22 + i * 33;
      canvas.fillRoundRect(cx, 38 + 3, 28, 38, 6, tft.color565(34, 76, 146));
      canvas.fillRoundRect(cx, 38, 28, 38, 6, tft.color565(248, 250, 252));
      canvas.drawRoundRect(cx, 38, 28, 38, 6, (i == nameCharIdx) ? TFT_RED : tft.color565(135, 178, 220));
      canvas.setTextSize(2);
      canvas.setTextColor(TFT_BLACK);
      canvas.setCursor(cx + 8, 49);
      canvas.print(myPet.name[i] ? myPet.name[i] : '_');
    }

    canvas.fillRoundRect(20, 110, 92, 44, 10, tft.color565(34, 76, 146));
    canvas.fillRoundRect(20, 107, 92, 44, 10, tft.color565(248, 250, 252));
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(44, 124);
    canvas.print("CHAR +");

    canvas.fillRoundRect(128, 110, 92, 44, 10, tft.color565(34, 76, 146));
    canvas.fillRoundRect(128, 107, 92, 44, 10, tft.color565(248, 250, 252));
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(154, 124);
    canvas.print("NEXT >");

    canvas.fillRoundRect(50, 184, 140, 46, 12, tft.color565(34, 76, 146));
    canvas.fillRoundRect(50, 181, 140, 46, 12, tft.color565(248, 250, 252));
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(92, 196);
    canvas.print("DONE");
  }
  else if (currentState == STATE_VISIT)
  {
    canvas.fillRoundRect(24, 96, 192, 24, 8, tft.color565(248, 250, 252));
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK);
    canvas.setCursor(42, 104);
    canvas.print("BLE disabled in Wi-Fi mode");

    drawPetCharacter(120, 165, myPet.type, "IDLE", animFrame, 0.8f);

    canvas.fillRoundRect(60, 220, 120, 42, 10, TFT_MAROON);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 233);
    canvas.print("BACK");
  }

  canvas.pushSprite(0, 0);
}

// ==========================================
// 8. 觸控手勢、捲動列表與各頁面操作
// ==========================================
void handleSettingsTouch(uint16_t tx, uint16_t ty, bool isNewPress)
{
  if (!isNewPress)
    return;

  if (ty >= 216 && ty <= 254 && tx >= 60 && tx <= 180)
  {
    confirmResetPet = false;
    resetMenuScroll();
    currentState = STATE_ACTIONS;
    return;
  }

  const int pill1Top = MENU_LIST_TOP;
  const int pill1Bot = MENU_LIST_TOP + MENU_ITEM_H + 3;
  const int pill2Top = MENU_LIST_TOP + MENU_ITEM_STEP;
  const int pill2Bot = pill2Top + MENU_ITEM_H + 3;

  if ((int)ty >= pill2Top && (int)ty <= pill2Bot && tx >= 18 && tx <= 214)
  {
    if (!confirmResetPet)
    {
      confirmResetPet = true;
    }
    else
    {
      resetPetToFactorySelect();
    }
    return;
  }

  confirmResetPet = false;

  if ((int)ty >= pill1Top && (int)ty <= pill1Bot && tx >= 18 && tx <= 214)
  {
    restoreSavedClock();
    openSetTimePage();
    currentState = STATE_SET_TIME;
    lastActivityTime = millis();
  }
}

void handleScrollableItemClick(int hitIdx)
{
  if (currentState == STATE_ACTIONS)
  {
    switch (hitIdx)
    {
    case 0:
      resetMenuScroll();
      currentState = STATE_FEED_SELECT;
      break;
    case 1:
      if (countBagItems() > 0)
      {
        resetMenuScroll();
        currentState = STATE_PLAY_ITEM_SELECT;
      }
      else
      {
        resetMenuScroll();
        startPlayOrWorkout(0);
      }
      break;
    case 2:
      resetMenuScroll();
      startNapAction();
      break;
    case 3:
      lastBoughtSlotIdx = -1;
      resetMenuScroll();
      currentState = STATE_ITEM_SELECT;
      break;
    case 4:
      resetMenuScroll();
      currentState = STATE_EARN_SELECT;
      break;
    case 5:
      resetMenuScroll();
      currentState = STATE_VISIT;
      friendFound = false;
      break;
    case 6:
      resetMenuScroll();
      currentState = STATE_PET_INFO;
      break;
    case 7:
      confirmResetPet = false;
      resetMenuScroll();
      currentState = STATE_SETTINGS;
      break;
    default:
      break;
    }
  }
  else if (currentState == STATE_EARN_SELECT)
  {
    switch (hitIdx)
    {
    case 0:
      resetMenuScroll();
      startEarnMiniGame(millis());
      currentState = STATE_EARN;
      break;
    case 1:
      resetMenuScroll();
      startMtrAlightGame();
      currentState = STATE_MTR_GAME;
      break;
    case 2:
      resetMenuScroll();
      enterShakeProteinStartPage();
      currentState = STATE_SHAKE_GAME;
      break;
    case 3:
      resetMenuScroll();
      enterPrBenchStartPage();
      currentState = STATE_BENCH_GAME;
      break;
    default:
      break;
    }
  }
  else if (currentState == STATE_ITEM_SELECT)
  {
    if (lastBoughtSlotIdx >= 0 && (millis() - lastBoughtAnimMs < 1300))
      return;

    ShopCardEntry entries[SHOP_MAX_CARDS];
    int totalCards = buildShopEntries(entries);
    if (hitIdx < 0 || hitIdx >= totalCards)
      return;

    const ShopCardEntry &entry = entries[hitIdx];
    if (entry.kind == 1)
    {
      if (!entry.owned && myPet.coins >= entry.price && addItemToBag(entry.id))
      {
        myPet.coins -= entry.price;
        lastBoughtKind = 1;
        lastBoughtItemId = entry.id;
        lastBoughtSlotIdx = hitIdx;
        lastBoughtAnimMs = millis();
        savePet();
      }
    }
    else if (entry.kind == 2)
    {
      if (myPet.coins >= entry.price && myPet.foodQty[entry.id] < 99)
      {
        myPet.coins -= entry.price;
        myPet.foodQty[entry.id]++;
        lastBoughtKind = 2;
        lastBoughtItemId = entry.id;
        lastBoughtSlotIdx = hitIdx;
        lastBoughtAnimMs = millis();
        savePet();
      }
    }
  }
  else if (currentState == STATE_FEED_SELECT)
  {
    static const int MAX_FEED_CARDS = 4 + FOOD_ITEM_COUNT + 4;
    FeedGridEntry feedEntries[MAX_FEED_CARDS];
    int totalFeedCards = buildFeedGridEntries(feedEntries, MAX_FEED_CARDS);
    if (hitIdx < 0 || hitIdx >= totalFeedCards)
      return;

    const FeedGridEntry &e = feedEntries[hitIdx];
    if (e.kind == 1)
    {
      if (!canUseEnhancer(myPet.stage))
        return;
      useSteroidItem();
      return;
    }
    if (e.kind == 2)
    {
      if (!canUseEnhancer(myPet.stage))
        return;
      useTestItem();
      return;
    }
    if (e.kind == 3)
    {
      useHairTonicItem();
      return;
    }
    if (e.kind == 4)
    {
      int fid = e.id;
      if (myPet.foodQty[fid] > 0)
      {
        myPet.foodQty[fid]--;
        selectedFoodType = fid;
        myPet.hunger = min(100, myPet.hunger + getFoodHungerGain(fid));
        myPet.happiness = min(100, myPet.happiness + getFoodHappyGain(fid));
        if (myPet.hunger > STARVE_HUNGER_THRESHOLD)
        {
          resetSurvivalTimers(true, false);
        }
        currentAction = "EAT";
        actionEndTime = millis() + 3000;
        lastAnimTime = millis();
        animFrame = 0;
        resetMenuScroll();
        savePet();
        markMainScreenDirty();
        currentState = STATE_MAIN;
      }
    }
  }
  else if (currentState == STATE_PLAY_ITEM_SELECT)
  {
    int bagIds[MAX_BAG_ITEMS];
    int bagCount = 0;
    for (int i = 0; i < MAX_BAG_ITEMS && bagCount < MAX_BAG_ITEMS; i++)
    {
      int id = myPet.bagItems[i];
      if (id >= 1 && id <= WORKOUT_ITEM_COUNT &&
          id != STEROID_ITEM_ID && id != HAIR_TONIC_ITEM_ID && id != TEST_ITEM_ID)
      {
        bool exists = false;
        for (int j = 0; j < bagCount; j++)
        {
          if (bagIds[j] == id)
          {
            exists = true;
            break;
          }
        }
        if (!exists)
        {
          bagIds[bagCount++] = id;
        }
      }
    }

    if (hitIdx >= 0 && hitIdx < bagCount)
    {
      resetMenuScroll();
      startPlayOrWorkout(bagIds[hitIdx]);
    }
    else if (hitIdx == bagCount)
    {
      resetMenuScroll();
      startPlayOrWorkout(0);
    }
  }
}

void handleTouch()
{
  uint16_t tx, ty;
  bool touching = tft.getTouch(&tx, &ty);

  if (myPet.isDead || currentState == STATE_DEAD)
  {
    currentState = STATE_DEAD;
    if (touching && !wasTouching && ty >= 204 && ty <= 246 && tx >= 44 && tx <= 196)
    {
      myPet.isDead = false;
      myPet.deathReason = DEATH_NONE;
      myPet.initialized = false;
      resetSurvivalTimers(true, true);
      savePet();
      currentState = STATE_SELECT;
    }
    wasTouching = touching;
    return;
  }

  if (currentState == STATE_RESET_GREETING || isBuyItemAnimActive(millis()))
  {
    wasTouching = touching;
    return;
  }

  if (touching)
  {
    if (isSleeping)
    {
      wakeUpFromSleep();
      touchStartX = lastTouchX = tx;
      touchStartY = lastTouchY = ty;
      wasTouching = true;
      swipeHandled = true;
      return;
    }

    if (millis() < wakeIgnoreTouchUntil)
    {
      return;
    }

    lastActivityTime = millis();

    if (!wasTouching)
    {
      touchStartX = tx;
      touchStartY = ty;
      swipeHandled = false;
      menuDragging = false;
      menuDidDrag = false;

      if (currentState == STATE_EARN_SELECT)
      {
        if (ty >= 224 && ty <= 262 && tx >= 60 && tx <= 180)
        {
          resetMenuScroll();
          currentState = STATE_ACTIONS;
          lastTouchX = tx;
          lastTouchY = ty;
          wasTouching = true;
          return;
        }
        if ((int)ty >= MENU_LIST_TOP && (int)ty <= MENU_LIST_BOTTOM)
        {
          menuDragging = true;
          menuDragStartY = ty;
          menuDragStartScrollY = menuScrollY;
          menuDidDrag = false;
          lastTouchX = tx;
          lastTouchY = ty;
          wasTouching = true;
          return;
        }
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if (currentState == STATE_EARN)
      {
        bool goBack = false;
        if (handleEarnMiniGameTouch(tx, ty, goBack) && goBack)
        {
          currentState = STATE_EARN_SELECT;
        }
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if (currentState == STATE_MTR_GAME)
      {
        if (!handleMtrGameTouch((int)tx, (int)ty))
        {
          currentState = STATE_EARN_SELECT;
        }
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if (currentState == STATE_SHAKE_GAME)
      {
        bool goBack = false;
        handleShakeProteinTouch(tx, ty, true, goBack);
        if (goBack)
        {
          currentState = STATE_EARN_SELECT;
        }
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if (currentState == STATE_BENCH_GAME)
      {
        bool goBack = false;
        handlePrBenchRushTouch(tx, ty, true, goBack);
        if (goBack)
        {
          currentState = STATE_EARN_SELECT;
        }
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if ((currentState == STATE_MAIN || currentState == STATE_STATS || currentState == STATE_ACTIONS) &&
          handleBottomNavTouch(tx, ty))
      {
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        swipeHandled = true;
        return;
      }

      if (currentState == STATE_ITEM_SELECT &&
          (int)ty >= GRID_LIST_TOP && (int)ty <= GRID_LIST_BOTTOM)
      {
        menuDragging = true;
        menuDragStartY = ty;
        menuDragStartScrollY = menuScrollY;
        menuDidDrag = false;
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if (currentState == STATE_FEED_SELECT &&
          (int)ty >= GRID_LIST_TOP && (int)ty <= GRID_LIST_BOTTOM)
      {
        menuDragging = true;
        menuDragStartY = ty;
        menuDragStartScrollY = menuScrollY;
        menuDidDrag = false;
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if ((currentState == STATE_ACTIONS || currentState == STATE_PLAY_ITEM_SELECT) &&
          (int)ty >= MENU_LIST_TOP && (int)ty <= MENU_LIST_BOTTOM)
      {
        menuDragging = true;
        menuDragStartY = ty;
        menuDragStartScrollY = menuScrollY;
        menuDidDrag = false;
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }

      if (currentState == STATE_SELECT)
      {
        unsigned long tNow = millis();
        randomSeed(micros() ^ tNow);
        myPet.type = 2;
        myPet.stage = 0;
        myPet.evoPoints = 0;
        myPet.hunger = 80;
        myPet.happiness = 80;
        myPet.fatigue = 0;
        myPet.steroidQty = 0;
        myPet.testQty = 0;
        myPet.hairTonicQty = 0;
        myPet.hairStage = HAIR_STAGE_FULL;
        myPet.isNapping = false;
        myPet.napStartMs = 0;
        myPet.isDead = false;
        myPet.deathReason = DEATH_NONE;
        resetSurvivalTimers(true, true);
        myPet.variant = random(0, LIFTER_VARIANT_COUNT);
        elapsedStageMs = 0;
        resetGreetingAnimActive = true;

        memset(myPet.name, 0, sizeof(myPet.name));
        strcpy(myPet.name, "MOCHI ");
        nameCharIdx = 0;
        myPet.initialized = true;
        savePet();
        startPostSelectGreetingAnim(tNow);
        resetGreetingStartMs = tNow;
        currentState = STATE_RESET_GREETING;
        lastTouchX = tx;
        lastTouchY = ty;
        wasTouching = true;
        return;
      }
      else if (currentState == STATE_RENAME)
      {
        if (ty >= 107 && ty <= 151)
        {
          if (tx < 120)
          {
            char c = myPet.name[nameCharIdx];
            const char *pos = strchr(nameCharset, c);
            int nextIdx = (pos == NULL) ? 0 : ((pos - nameCharset + 1) % strlen(nameCharset));
            myPet.name[nameCharIdx] = nameCharset[nextIdx];
          }
          else
          {
            nameCharIdx = (nameCharIdx + 1) % 6;
          }
        }
        else if (ty >= 181 && ty <= 227)
        {
          savePet();
          markMainScreenDirty();
          currentState = STATE_MAIN;
        }
      }
      else if (currentState == STATE_PET_INFO)
      {
        if (ty >= 222 && ty <= 260 && tx >= 60 && tx <= 180)
        {
          resetMenuScroll();
          currentState = STATE_ACTIONS;
        }
      }
      else if (currentState == STATE_FEED_SELECT || currentState == STATE_ITEM_SELECT || currentState == STATE_PLAY_ITEM_SELECT)
      {
        if (ty >= 228 && ty <= 264 && tx >= 60 && tx <= 180)
        {
          lastBoughtSlotIdx = -1;
          resetMenuScroll();
          currentState = STATE_ACTIONS;
        }
      }
      else if (currentState == STATE_SETTINGS)
      {
        handleSettingsTouch(tx, ty, true);
      }
      else if (currentState == STATE_SET_TIME)
      {
        handleSetTimeTouch(tx, ty, true);
      }
      else if (currentState == STATE_VISIT)
      {
        if (ty > 215)
        {
          resetMenuScroll();
          currentState = STATE_ACTIONS;
        }
      }
    }
    else
    {
      if (menuDragging)
      {
        int dyDrag = (int)ty - menuDragStartY;
        if (abs(dyDrag) > 6)
        {
          menuDidDrag = true;
          int maxS = 0;
          if (currentState == STATE_ITEM_SELECT)
          {
            maxS = getCardGridMaxScrollY(getShopTotalCardCount());
          }
          else if (currentState == STATE_FEED_SELECT)
          {
            FeedGridEntry tmpFeed[4 + FOOD_ITEM_COUNT];
            int feedCnt = buildFeedGridEntries(tmpFeed, 4 + FOOD_ITEM_COUNT);
            maxS = getCardGridMaxScrollY(feedCnt);
          }
          else if (currentState == STATE_ACTIONS)
          {
            maxS = getMaxMenuScrollY(8);
          }
          else if (currentState == STATE_EARN_SELECT)
          {
            maxS = getMaxMenuScrollY(4);
          }
          else if (currentState == STATE_PLAY_ITEM_SELECT)
          {
            maxS = getMaxMenuScrollY(countBagItems() + 1);
          }
          menuScrollY = constrain(menuDragStartScrollY - dyDrag, 0, maxS);
        }
      }
      else
      {
        int dx = (int)tx - (int)touchStartX;
        int dy = (int)ty - (int)touchStartY;

        if (!swipeHandled && abs(dx) > 45 && abs(dx) > abs(dy) * 1.2)
        {
          if (dx < 0 && currentState == STATE_LV_UI)
          {
            markMainScreenDirty();
            currentState = STATE_MAIN;
            swipeHandled = true;
          }
        }
        else if (!swipeHandled && currentState == STATE_MAIN && ty > 60 && ty < 225)
        {
          int dist = abs((int)tx - (int)lastTouchX) + abs((int)ty - (int)lastTouchY);
          petDistance += dist;
          if (petDistance > 95)
          {
            petDistance = 0;
            myPet.happiness = min(100, myPet.happiness + 5);
            myPet.fatigue = max(0, myPet.fatigue - 2);
            if (myPet.fatigue < EXHAUST_FATIGUE_THRESHOLD)
            {
              resetSurvivalTimers(false, true);
            }
            if (!isNappingActive(millis()))
            {
              currentAction = "PET";
              actionEndTime = millis() + 1800;
            }
            lastAnimTime = millis();
            animFrame = 0;
            markMainScreenDirty();
            savePet();
          }
        }
      }
    }
    lastTouchX = tx;
    lastTouchY = ty;
  }
  else
  {
    if (menuDragging && !menuDidDrag)
    {
      if (currentState == STATE_ITEM_SELECT)
      {
        int totalShopCards = getShopTotalCardCount();
        int hitIdx = hitTestCardGrid((int)lastTouchX, (int)lastTouchY, menuScrollY, totalShopCards);
        if (hitIdx >= 0)
        {
          handleScrollableItemClick(hitIdx);
        }
      }
      else if (currentState == STATE_FEED_SELECT)
      {
        FeedGridEntry feedEntries[4 + FOOD_ITEM_COUNT];
        int totalFeedCards = buildFeedGridEntries(feedEntries, 4 + FOOD_ITEM_COUNT);
        int hitIdx = hitTestCardGrid((int)lastTouchX, (int)lastTouchY, menuScrollY, totalFeedCards);
        if (hitIdx >= 0)
        {
          handleScrollableItemClick(hitIdx);
        }
      }
      else if ((currentState == STATE_ACTIONS || currentState == STATE_EARN_SELECT || currentState == STATE_PLAY_ITEM_SELECT) &&
               (int)lastTouchY >= MENU_LIST_TOP && (int)lastTouchY <= MENU_LIST_BOTTOM &&
               (int)lastTouchX >= 16 && (int)lastTouchX <= 220)
      {
        int contentY = (int)lastTouchY - MENU_LIST_TOP + menuScrollY;
        int hitIdx = contentY / MENU_ITEM_STEP;
        int offsetInItem = contentY % MENU_ITEM_STEP;
        if (hitIdx >= 0 && offsetInItem <= MENU_ITEM_H)
        {
          handleScrollableItemClick(hitIdx);
        }
      }
    }
    menuDragging = false;
    menuDidDrag = false;
    swipeHandled = false;
  }
  wasTouching = touching;
}

void setup()
{
  Serial.begin(115200);
  tft.init();
  tft.setRotation(0);
  tft.setBrightness(200);
  canvas.createSprite(240, 280);

  initSquareLineUI();
  loadPet();
  unsigned long t0 = millis();
  lastActivityTime = t0;
  lastStageCheckTime = t0;
  lastHungerDecayTime = t0;
  lastHappyDecayTime = t0;
  lastFatigueUpdateTime = t0;

  restoreSavedClock();
  lastActivityTime = millis();
}

void loop()
{
  unsigned long now = millis();

  handleTouch();

  if (lastStageCheckTime == 0)
    lastStageCheckTime = now;
  unsigned long dtStage = now - lastStageCheckTime;
  lastStageCheckTime = now;

  if (myPet.isDead || currentState == STATE_DEAD)
  {
    currentState = STATE_DEAD;
    renderUI();
    delay(20);
    return;
  }

  unsigned long effectiveResetDuration = (RESET_ANIM_DURATION_MS > 0) ? RESET_ANIM_DURATION_MS : 4000;
  if (currentState == STATE_RESET_GREETING &&
      (!isResetGreetingAnimActive() || (now >= resetGreetingStartMs && (now - resetGreetingStartMs >= effectiveResetDuration))))
  {
    resetGreetingAnimActive = false;
    nameCharIdx = 0;
    currentState = STATE_RENAME;
  }

  bool inGreeting = (currentState == STATE_RESET_GREETING) || isBuyItemAnimActive(now);
  bool napActive = isNappingActive(now);
  if (napActive && currentAction != "NAP")
  {
    currentAction = "NAP";
  }

  if (!isSleeping && !inGreeting && myPet.initialized)
  {
    unsigned long hInterval = getHungerDecayIntervalMs(myPet.type, myPet.stage);
    unsigned long cInterval = getHappyDecayIntervalMs(myPet.type, myPet.stage);
    unsigned long fInterval = napActive ? 2000UL : 15000UL;

    if (now - lastHungerDecayTime >= hInterval)
    {
      lastHungerDecayTime = now;
      myPet.hunger = max(0, myPet.hunger - 1);
      savePet();
    }
    if (now - lastHappyDecayTime >= cInterval)
    {
      lastHappyDecayTime = now;
      myPet.happiness = max(0, myPet.happiness - 1);
      savePet();
    }
    if (now - lastFatigueUpdateTime >= fInterval)
    {
      lastFatigueUpdateTime = now;
      if (napActive)
      {
        myPet.fatigue = max(0, myPet.fatigue - 5);
        if (myPet.fatigue < EXHAUST_FATIGUE_THRESHOLD)
        {
          resetSurvivalTimers(false, true);
        }
      }
      else
      {
        myPet.fatigue = min(100, myPet.fatigue + 1);
      }
      savePet();
    }

    int deadReason = DEATH_NONE;
    int survStatus = stepSurvivalTimers(dtStage, deadReason);
    if (survStatus == 1)
    {
      savePet();
      markMainScreenDirty();
    }
    else if (survStatus == 2)
    {
      currentAction = "DEAD";
      activePlayItem = 0;
      savePet();
      currentState = STATE_DEAD;
      renderUI();
      delay(20);
      return;
    }
  }

  if (!isSleeping && !inGreeting && !wifiSyncBusy &&
      currentState != STATE_VISIT && currentState != STATE_MTR_GAME &&
      currentState != STATE_SHAKE_GAME && currentState != STATE_BENCH_GAME &&
      (now - lastActivityTime >= IDLE_TIMEOUT_MS))
  {
    enterSleepMode();
    return;
  }

  if (isSleeping)
  {
    delay(50);
    return;
  }

  updateWakeGift(now);

  if (!inGreeting && currentState == STATE_LV_UI)
  {
    pumpLVGLTicks();
    renderWatchFacePage();
    delay(20);
    return;
  }

  if (!inGreeting && currentState == STATE_EARN)
  {
    updateEarnMiniGame(now);
  }

  if (!inGreeting && currentState == STATE_MTR_GAME)
  {
    updateMtrAlightGame();
  }

  if (!inGreeting && currentState == STATE_SHAKE_GAME)
  {
    updateShakeProteinGame(now);
  }

  if (!inGreeting && currentState == STATE_BENCH_GAME)
  {
    updatePrBenchGame(now);
  }

  if (now - lastAnimTime > 300)
  {
    lastAnimTime = now;
    animFrame = (animFrame + 1) % 4;
  }

  if (!inGreeting && !isWakeGiftActive() && currentAction != "IDLE")
  {
    if (currentAction == "NAP")
    {
      if (!isNappingActive(now))
      {
        currentAction = "IDLE";
        actionEndTime = 0;
        markMainScreenDirty();
      }
    }
    else if (now > actionEndTime)
    {
      currentAction = "IDLE";
      if (activePlayItem > 0)
      {
        activePlayItem = 0;
      }
      markMainScreenDirty();
    }
  }

  renderUI();
  delay(20);
}