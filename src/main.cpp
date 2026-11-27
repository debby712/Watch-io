#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <time.h>
#include <math.h>
#include <lvgl.h>

extern "C"
{
#include "ui/ui.h"
}

// ==========================================
// 0. Wi-Fi 與 UTC+8 NTP 設定
// ==========================================
static const long GMT_OFFSET_SEC = 8 * 3600; // UTC+8
static const int DAYLIGHT_SEC = 0;
static const char *NTP_SERVER_1 = "pool.ntp.org";
static const char *NTP_SERVER_2 = "time.nist.gov";

char wifiSsid[33] = "";
char wifiPassword[65] = "";
String wifiStatusMsg = "NOT SET";

unsigned long lastNtpSyncAttempt = 0;
const unsigned long NTP_RESYNC_INTERVAL_MS = 30UL * 60UL * 1000UL;

// Wi-Fi 掃描、密碼輸入與重置確認狀態
static const int MAX_SCAN_ITEMS = 5;
String scannedSSIDs[MAX_SCAN_ITEMS];
int scannedRSSIs[MAX_SCAN_ITEMS];
int scannedCount = 0;
int selectedSsidIdx = -1;

bool editingPassword = false;
bool confirmResetPet = false;
int editPassIdx = 0;
int editCharIdx = 0;
const char passCharset[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789"
    "!@#$%^&*()-_=+.";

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
// 2. 頁面狀態、寵物資料與共用計時變數
// ==========================================
enum ScreenState
{
  STATE_SELECT,
  STATE_RENAME,
  STATE_LV_UI,       // 右滑進入：SquareLine 指針錶面
  STATE_MAIN,        // 中央主畫面：寵物互動與摸摸
  STATE_ACTIONS,     // 左滑進入：FEED / PLAY(or WORKOUT) / ITEM / VISIT 功能頁
  STATE_FEED_SELECT, // 點擊 FEED 進入：食物選擇頁
  STATE_ITEM_SELECT, // 點擊 ITEM 進入：依角色選擇玩具或健身器材
  STATE_SETTINGS,    // ACTIONS 再左滑進入：Detect Wi-Fi / Password / Reset 設定頁
  STATE_VISIT        // 連線串門子畫面
};
ScreenState currentState = STATE_SELECT;

struct PetData
{
  bool initialized = false;
  int type = 0; // 0: CAT, 1: DOG, 2: LIFTER
  char name[12] = "MOCHI";
  int hunger = 80;
  int happiness = 80;
  int coins = 2000;  // 預設 2000
  int ownedItem = 0; // 0: 無, 1: BELL, 2: BALL, 3: DUMBELL, 4: TREADMILL
};

PetData myPet;
PetData friendPet;
bool friendFound = false;
unsigned long lastFriendSeen = 0;

int selectedFoodType = 0; // 0: BONE, 1: FISH, 2: MEAT

// 1 分鐘無操作自動休眠
const unsigned long IDLE_TIMEOUT_MS = 60000;
unsigned long lastActivityTime = 0;
bool isSleeping = false;
unsigned long wakeIgnoreTouchUntil = 0;

// 動畫與計時器
unsigned long lastDecayTime = 0;
unsigned long lastAnimTime = 0;
unsigned long lastLvTickTime = 0;
unsigned long actionEndTime = 0;
String currentAction = "IDLE";
int animFrame = 0;
int petDistance = 0;

// 滑動手勢追蹤
uint16_t touchStartX = 0, touchStartY = 0;
uint16_t lastTouchX = 0, lastTouchY = 0;
bool wasTouching = false;
bool swipeHandled = false;

// 寵物改名用變數
int nameCharIdx = 0;
const char nameCharset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";

// 指針錶物件與端點陣列（LVGL 8.x）
static lv_obj_t *hourHandObj = nullptr;
static lv_obj_t *minHandObj = nullptr;
static lv_obj_t *secHandObj = nullptr;
static lv_point_t hourPts[2];
static lv_point_t minPts[2];
static lv_point_t secPts[2];

// ==========================================
// 3. Pixel 公仔、食物與道具點陣圖資料
// ==========================================
// 0=透明, 1=深色輪廓/五官, 2=主色, 3=陰影/腮紅/耳內, 4=眼亮點
const uint8_t DOG_PIXEL_16[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {1, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 4, 1, 2, 2, 1, 4, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 1, 1, 2, 2, 1, 1, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 2, 2, 1, 1, 2, 2, 2, 1, 2, 2, 1},
    {1, 2, 2, 1, 2, 2, 1, 2, 2, 1, 2, 2, 1, 2, 2, 1},
    {0, 1, 2, 1, 2, 3, 3, 3, 3, 3, 3, 2, 1, 2, 1, 0},
    {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 3, 3, 2, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

const uint8_t CAT_PIXEL_16[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {0, 1, 2, 3, 1, 0, 0, 0, 0, 0, 0, 1, 3, 2, 1, 0},
    {0, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 2, 2, 4, 1, 2, 2, 2, 2, 1, 4, 2, 2, 2, 1},
    {1, 2, 2, 2, 1, 1, 2, 3, 3, 2, 1, 1, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 2, 2, 1},
    {0, 1, 2, 2, 3, 3, 1, 2, 2, 1, 3, 3, 2, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 1, 0},
    {0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 1, 3, 1, 1, 1, 1, 1, 3, 3, 3, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

// 舉重角色（移除 Barbell、雙手放下）[cite: 3]
const uint8_t LIFTER_PIXEL_16[16][16] = {
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 2, 4, 1, 2, 2, 2, 2, 1, 4, 2, 1, 0, 0},
    {0, 0, 1, 2, 1, 1, 2, 2, 2, 2, 1, 1, 2, 1, 0, 0},
    {0, 0, 1, 3, 2, 2, 2, 1, 1, 2, 2, 2, 3, 1, 0, 0},
    {0, 0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 1, 0, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 1, 2, 2, 1, 3, 3, 3, 3, 3, 3, 1, 2, 2, 1, 0},
    {0, 0, 1, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 1, 0, 0},
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 1, 2, 2, 1, 0, 0, 0},
    {0, 0, 0, 1, 4, 4, 1, 0, 0, 1, 4, 4, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0}};

const uint8_t BONE_PIXEL_8[8][8] = {
    {0, 1, 1, 0, 0, 1, 1, 0},
    {1, 2, 2, 1, 1, 2, 2, 1},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 3, 3, 1, 0, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {1, 2, 2, 1, 1, 2, 2, 1},
    {0, 1, 1, 0, 0, 1, 1, 0}};

const uint8_t FISH_PIXEL_8[8][8] = {
    {0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 1, 2, 3, 2, 2, 1, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 1, 2, 1, 1, 2, 1, 0}};

const uint8_t MEAT_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 2, 2, 3, 1, 0},
    {1, 2, 2, 3, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 2, 3, 2, 2, 3, 2, 1},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0}};

// 貓狗玩具 1：鈴鐺 BELL (8x8)
const uint8_t BELL_PIXEL_8[8][8] = {
    {0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 1, 2, 2, 1, 0, 0},
    {0, 1, 2, 2, 2, 2, 1, 0},
    {0, 1, 2, 3, 3, 2, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 0, 1, 3, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0}};

// 貓狗玩具 2：毛球 BALL (8x8)
const uint8_t BALL_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 2, 3, 2, 2, 1, 0},
    {1, 2, 3, 2, 2, 2, 2, 1},
    {1, 2, 2, 2, 3, 2, 2, 1},
    {1, 2, 2, 3, 2, 2, 2, 1},
    {1, 2, 2, 2, 2, 2, 3, 1},
    {0, 1, 2, 2, 2, 3, 1, 0},
    {0, 0, 1, 1, 1, 1, 0, 0}};

// 人類器材 1：啞鈴 DUMBELL (8x8)
const uint8_t DUMBELL_PIXEL_8[8][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 0, 0, 0, 0, 1, 1},
    {1, 2, 1, 0, 0, 1, 2, 1},
    {1, 2, 1, 1, 1, 1, 2, 1},
    {1, 2, 1, 3, 3, 1, 2, 1},
    {1, 2, 1, 0, 0, 1, 2, 1},
    {1, 1, 0, 0, 0, 0, 1, 1},
    {0, 0, 0, 0, 0, 0, 0, 0}};

// 人類器材 2：跑步機 TREADMILL (8x8)
const uint8_t TREADMILL_PIXEL_8[8][8] = {
    {0, 0, 1, 1, 0, 0, 0, 0},
    {0, 0, 1, 3, 0, 0, 0, 0},
    {0, 0, 1, 2, 0, 0, 0, 0},
    {0, 0, 1, 2, 1, 0, 0, 0},
    {0, 1, 1, 2, 2, 1, 1, 0},
    {1, 2, 2, 2, 2, 2, 2, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {0, 1, 0, 0, 0, 0, 1, 0}};

// ==========================================
// 4. C++ 函式原型宣告
// ==========================================
void saveWiFiCreds();
void loadWiFiCreds();
void scanNearbyWiFi();
bool connectAndSyncNTP(uint32_t timeoutMs);
void initWiFiAndNTP(uint32_t timeoutMs);
void checkPeriodicNTPSync(unsigned long now);
bool readCurrentLocalTime(int &hh, int &mm, int &ss, int &day, unsigned long now);
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p);
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data);
void pumpLVGLTicks();
void initAnalogHandsOnLVUI();
void updateAnalogClockLVUI(int hh, int mm, int ss);
void initSquareLineUI();
void updateSquareLineClockUI(int hh, int mm, int ss, int day, const char *petName, int hunger, int happy);
void savePet();
void loadPet();
void resetPetData();
void enterSleepMode();
void wakeUpFromSleep();
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len);
void initESPNow();
void broadcastMyPet();
void drawPixelPet16(int cx, int cy, const uint8_t sprite[16][16], int scale,
                    uint16_t mainCol, uint16_t accentCol, uint16_t eyeHiCol);
void drawPixelSprite8(int cx, int cy, const uint8_t sprite[8][8], int scale,
                      uint16_t mainCol, uint16_t accentCol);
void drawEatingFoodAnimation(int cx, int cy, int frame);
void drawPetCharacter(int cx, int cy, int type, String state, int frame);
void drawProgressBar(int x, int y, int w, int h, int val, uint16_t color, String label);
void drawPageDots(int activeIdx, int yPos);
void renderActionsPage();
void renderFeedSelectPage();
void renderItemSelectPage();
void renderSettingsPage();
void renderUI();
void handleSettingsTouch(uint16_t tx, uint16_t ty, bool isNewPress);
void handleTouch();

// ==========================================
// 5. Wi-Fi 掃描、密碼儲存與 UTC+8 NTP
// ==========================================
void saveWiFiCreds()
{
  prefs.begin("wifi_cfg", false);
  prefs.putString("ssid", wifiSsid);
  prefs.putString("pass", wifiPassword);
  prefs.end();
}

void loadWiFiCreds()
{
  prefs.begin("wifi_cfg", true);
  String s = prefs.getString("ssid", "");
  String p = prefs.getString("pass", "");
  prefs.end();

  strncpy(wifiSsid, s.c_str(), sizeof(wifiSsid) - 1);
  wifiSsid[sizeof(wifiSsid) - 1] = '\0';

  strncpy(wifiPassword, p.c_str(), sizeof(wifiPassword) - 1);
  wifiPassword[sizeof(wifiPassword) - 1] = '\0';

  if (strlen(wifiSsid) > 0)
  {
    wifiStatusMsg = "SAVED";
  }
  else
  {
    wifiStatusMsg = "NOT SET";
  }
}

void scanNearbyWiFi()
{
  wifiStatusMsg = "SCANNING...";
  renderUI();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false);
  delay(80);

  int n = WiFi.scanNetworks(/*async=*/false, /*show_hidden=*/false);
  scannedCount = 0;
  selectedSsidIdx = -1;

  for (int i = 0; i < n && scannedCount < MAX_SCAN_ITEMS; i++)
  {
    String foundSsid = WiFi.SSID(i);
    if (foundSsid.length() == 0)
      continue;

    bool duplicate = false;
    for (int j = 0; j < scannedCount; j++)
    {
      if (scannedSSIDs[j] == foundSsid)
      {
        duplicate = true;
        break;
      }
    }
    if (duplicate)
      continue;

    scannedSSIDs[scannedCount] = foundSsid;
    scannedRSSIs[scannedCount] = WiFi.RSSI(i);
    if (foundSsid == String(wifiSsid))
    {
      selectedSsidIdx = scannedCount;
    }
    scannedCount++;
  }

  WiFi.scanDelete();

  if (scannedCount > 0 && selectedSsidIdx < 0)
  {
    selectedSsidIdx = 0;
    strncpy(wifiSsid, scannedSSIDs[0].c_str(), sizeof(wifiSsid) - 1);
    wifiSsid[sizeof(wifiSsid) - 1] = '\0';
  }

  wifiStatusMsg = (scannedCount > 0) ? "SELECT SSID" : "NO AP FOUND";
}

bool connectAndSyncNTP(uint32_t timeoutMs)
{
  lastNtpSyncAttempt = millis();
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  if (strlen(wifiSsid) == 0)
  {
    wifiStatusMsg = "NO SSID";
    return false;
  }

  wifiStatusMsg = "CONNECTING...";
  renderUI();

  WiFi.disconnect(false);
  delay(80);
  WiFi.begin(wifiSsid, wifiPassword);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs)
  {
    delay(200);
  }

  configTime(GMT_OFFSET_SEC, DAYLIGHT_SEC, NTP_SERVER_1, NTP_SERVER_2);

  if (WiFi.status() == WL_CONNECTED)
  {
    saveWiFiCreds();
    struct tm timeinfo;
    uint32_t ntpStart = millis();
    while (!getLocalTime(&timeinfo, 200) && (millis() - ntpStart) < 3000)
    {
      delay(100);
    }
    if (getLocalTime(&timeinfo, 50) && timeinfo.tm_year > (2020 - 1900))
    {
      wifiStatusMsg = "NTP OK (UTC+8)";
    }
    else
    {
      wifiStatusMsg = "WIFI OK";
    }
    return true;
  }

  wifiStatusMsg = "CONN FAILED";
  return false;
}

void initWiFiAndNTP(uint32_t timeoutMs)
{
  loadWiFiCreds();
  if (strlen(wifiSsid) > 0)
  {
    connectAndSyncNTP(timeoutMs);
  }
  else
  {
    configTime(GMT_OFFSET_SEC, DAYLIGHT_SEC, NTP_SERVER_1, NTP_SERVER_2);
  }
}

void checkPeriodicNTPSync(unsigned long now)
{
  if (now - lastNtpSyncAttempt < NTP_RESYNC_INTERVAL_MS)
    return;
  if (strlen(wifiSsid) == 0)
    return;

  struct tm timeinfo;
  bool hasValidTime = getLocalTime(&timeinfo, 5) && (timeinfo.tm_year > (2020 - 1900));
  if (WiFi.status() != WL_CONNECTED || !hasValidTime)
  {
    connectAndSyncNTP(4000);
  }
  else
  {
    lastNtpSyncAttempt = now;
    configTime(GMT_OFFSET_SEC, DAYLIGHT_SEC, NTP_SERVER_1, NTP_SERVER_2);
  }
}

bool readCurrentLocalTime(int &hh, int &mm, int &ss, int &day, unsigned long now)
{
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 5) && timeinfo.tm_year > (2020 - 1900))
  {
    hh = timeinfo.tm_hour;
    mm = timeinfo.tm_min;
    ss = timeinfo.tm_sec;
    day = timeinfo.tm_mday;
    return true;
  }

  unsigned long totalSec = now / 1000;
  hh = (12 + (totalSec / 3600)) % 24;
  mm = (totalSec / 60) % 60;
  ss = totalSec % 60;
  day = 0;
  return false;
}

// ==========================================
// 6. LVGL 8.x 驅動與指針錶邏輯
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
  uint16_t tx, ty;
  if (currentState == STATE_LV_UI && !isSleeping && tft.getTouch(&tx, &ty))
  {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = tx;
    data->point.y = ty;
  }
  else
  {
    data->state = LV_INDEV_STATE_REL;
  }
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

static void setHandPoints(lv_point_t pts[2], int cx, int cy, int length, float angleDeg)
{
  float rad = angleDeg * 0.01745329f; // 0 deg = 12 點鐘方向
  pts[0].x = cx;
  pts[0].y = cy;
  pts[1].x = cx + (int)(sinf(rad) * length);
  pts[1].y = cy - (int)(cosf(rad) * length);
}

void initAnalogHandsOnLVUI()
{
  lv_obj_t *parent = lv_scr_act();
  if (parent == nullptr)
    return;

  // 若 ui.h 有 ui_LblTime，隱藏原本文字改由指針呈現
  // if (ui_LblTime != nullptr) {
  //   lv_obj_add_flag(ui_LblTime, LV_OBJ_FLAG_HIDDEN);
  // }

  const int cx = 120;
  const int cy = 140;

  setHandPoints(hourPts, cx, cy, 48, 0.0f);
  setHandPoints(minPts, cx, cy, 74, 0.0f);
  setHandPoints(secPts, cx, cy, 86, 0.0f);

  static lv_style_t styleHour;
  lv_style_init(&styleHour);
  lv_style_set_line_color(&styleHour, lv_color_white());
  lv_style_set_line_width(&styleHour, 5);
  lv_style_set_line_rounded(&styleHour, true);

  static lv_style_t styleMin;
  lv_style_init(&styleMin);
  lv_style_set_line_color(&styleMin, lv_palette_main(LV_PALETTE_CYAN));
  lv_style_set_line_width(&styleMin, 3);
  lv_style_set_line_rounded(&styleMin, true);

  static lv_style_t styleSec;
  lv_style_init(&styleSec);
  lv_style_set_line_color(&styleSec, lv_palette_main(LV_PALETTE_RED));
  lv_style_set_line_width(&styleSec, 2);
  lv_style_set_line_rounded(&styleSec, true);

  hourHandObj = lv_line_create(parent);
  lv_line_set_points(hourHandObj, hourPts, 2);
  lv_obj_add_style(hourHandObj, &styleHour, 0);

  minHandObj = lv_line_create(parent);
  lv_line_set_points(minHandObj, minPts, 2);
  lv_obj_add_style(minHandObj, &styleMin, 0);

  secHandObj = lv_line_create(parent);
  lv_line_set_points(secHandObj, secPts, 2);
  lv_obj_add_style(secHandObj, &styleSec, 0);
}

void updateAnalogClockLVUI(int hh, int mm, int ss)
{
  const int cx = 120;
  const int cy = 140;

  float hourAngle = ((hh % 12) + mm / 60.0f) * 30.0f;
  float minAngle = (mm + ss / 60.0f) * 6.0f;
  float secAngle = ss * 6.0f;

  if (hourHandObj != nullptr)
  {
    setHandPoints(hourPts, cx, cy, 48, hourAngle);
    lv_line_set_points(hourHandObj, hourPts, 2);
  }
  if (minHandObj != nullptr)
  {
    setHandPoints(minPts, cx, cy, 74, minAngle);
    lv_line_set_points(minHandObj, minPts, 2);
  }
  if (secHandObj != nullptr)
  {
    setHandPoints(secPts, cx, cy, 86, secAngle);
    lv_line_set_points(secHandObj, secPts, 2);
  }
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
  initAnalogHandsOnLVUI();
  lastLvTickTime = millis();
}

void updateSquareLineClockUI(int hh, int mm, int ss, int day, const char *petName, int hunger, int happy)
{
  pumpLVGLTicks();

  char dayBuf[4];
  if (day > 0)
  {
    snprintf(dayBuf, sizeof(dayBuf), "%02d", day);
  }
  else
  {
    snprintf(dayBuf, sizeof(dayBuf), "--");
  }

  (void)hh;
  (void)mm;
  (void)petName;
  (void)hunger;
  (void)happy;

  // 若 ui.h 中名稱為 ui_LblDate，取消下方註解即可顯示 DD 日期
  // if (ui_LblDate != nullptr) {
  //   lv_label_set_text(ui_LblDate, dayBuf);
  // }
  (void)dayBuf;

  updateAnalogClockLVUI(hh, mm, ss);
}

// ==========================================
// 7. 存檔、重置、休眠與 ESP-NOW
// ==========================================
void savePet()
{
  prefs.begin("tamagotchi", false);
  prefs.putBool("init", true);
  prefs.putInt("type", myPet.type);
  prefs.putString("name", myPet.name);
  prefs.putInt("hunger", myPet.hunger);
  prefs.putInt("happy", myPet.happiness);
  prefs.putInt("coins", myPet.coins);
  prefs.putInt("item", myPet.ownedItem);
  prefs.end();
}

void loadPet()
{
  prefs.begin("tamagotchi", true);
  myPet.initialized = prefs.getBool("init", false);
  if (myPet.initialized)
  {
    myPet.type = prefs.getInt("type", 0);
    String n = prefs.getString("name", "MOCHI");
    strncpy(myPet.name, n.c_str(), sizeof(myPet.name));
    myPet.hunger = prefs.getInt("hunger", 80);
    myPet.happiness = prefs.getInt("happy", 80);
    myPet.coins = prefs.getInt("coins", 2000);
    myPet.ownedItem = prefs.getInt("item", 0);
    currentState = STATE_MAIN;
  }
  prefs.end();
}

void resetPetData()
{
  prefs.begin("tamagotchi", false);
  prefs.clear();
  prefs.end();

  myPet.initialized = false;
  myPet.type = 0;
  memset(myPet.name, 0, sizeof(myPet.name));
  strcpy(myPet.name, "MOCHI");
  myPet.hunger = 80;
  myPet.happiness = 80;
  myPet.coins = 2000;
  myPet.ownedItem = 0;

  currentAction = "IDLE";
  animFrame = 0;
  petDistance = 0;
  nameCharIdx = 0;
  confirmResetPet = false;
  editingPassword = false;

  currentState = STATE_SELECT;
}

void enterSleepMode()
{
  if (isSleeping)
    return;
  savePet();
  isSleeping = true;
  editingPassword = false;
  confirmResetPet = false;
  currentAction = "IDLE";
  tft.setBrightness(0);
  esp_sleep_enable_timer_wakeup(200000);
  esp_light_sleep_start();
}

void wakeUpFromSleep()
{
  if (!isSleeping)
    return;
  isSleeping = false;
  lastActivityTime = millis();
  wakeIgnoreTouchUntil = millis() + 350;
  tft.setBrightness(200);
  lastLvTickTime = millis();
}

uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void OnDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len)
{
  if (len == sizeof(PetData))
  {
    memcpy(&friendPet, incomingData, sizeof(PetData));
    friendFound = true;
    lastFriendSeen = millis();
  }
}

void initESPNow()
{
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK)
    return;
  esp_now_register_recv_cb(OnDataRecv);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);
}

void broadcastMyPet()
{
  esp_now_send(broadcastAddress, (uint8_t *)&myPet, sizeof(PetData));
}

// ==========================================
// 8. Pixel 公仔繪製與各頁面渲染
// ==========================================
void drawPixelPet16(int cx, int cy, const uint8_t sprite[16][16], int scale,
                    uint16_t mainCol, uint16_t accentCol, uint16_t eyeHiCol)
{
  int startX = cx - (16 * scale) / 2;
  int startY = cy - (16 * scale) / 2;

  for (int y = 0; y < 16; y++)
  {
    for (int x = 0; x < 16; x++)
    {
      uint8_t px = sprite[y][x];
      if (px == 0)
        continue;

      uint16_t col = TFT_BLACK;
      if (px == 2)
        col = mainCol;
      else if (px == 3)
        col = accentCol;
      else if (px == 4)
        col = eyeHiCol;

      canvas.fillRect(startX + x * scale, startY + y * scale, scale, scale, col);
    }
  }
}

void drawPixelSprite8(int cx, int cy, const uint8_t sprite[8][8], int scale,
                      uint16_t mainCol, uint16_t accentCol)
{
  int startX = cx - (8 * scale) / 2;
  int startY = cy - (8 * scale) / 2;

  for (int y = 0; y < 8; y++)
  {
    for (int x = 0; x < 8; x++)
    {
      uint8_t px = sprite[y][x];
      if (px == 0)
        continue;

      uint16_t col = TFT_BLACK;
      if (px == 2)
        col = mainCol;
      else if (px == 3)
        col = accentCol;

      canvas.fillRect(startX + x * scale, startY + y * scale, scale, scale, col);
    }
  }
}

void drawEatingFoodAnimation(int cx, int cy, int frame)
{
  int step = frame % 4;
  int foodX = cx + 40 - (step * 5);
  int foodY = cy + 6 + ((step % 2 == 0) ? -4 : 4);

  if (step < 3)
  {
    if (selectedFoodType == 0)
    {
      drawPixelSprite8(foodX, foodY, BONE_PIXEL_8, 3,
                       TFT_WHITE, tft.color565(200, 205, 215));
    }
    else if (selectedFoodType == 1)
    {
      drawPixelSprite8(foodX, foodY, FISH_PIXEL_8, 3,
                       tft.color565(120, 195, 235), TFT_YELLOW);
    }
    else
    {
      drawPixelSprite8(foodX, foodY, MEAT_PIXEL_8, 3,
                       tft.color565(215, 85, 75), TFT_PINK);
    }
  }
  else
  {
    canvas.fillRect(cx + 28, cy - 10, 6, 6, TFT_YELLOW);
    canvas.fillRect(cx + 38, cy + 4, 6, 6, TFT_ORANGE);
  }
}

void drawPetCharacter(int cx, int cy, int type, String state, int frame)
{
  int bounce = (frame % 2 == 0) ? 0 : -4;
  if (state == "PLAY")
    bounce = (frame % 2 == 0) ? -10 : 3;
  if (state == "EAT")
    bounce = (frame % 2 == 0) ? -3 : 2;
  cy += bounce;

  const int scale = 4; // 16x16 * 4 = 64x64 像素

  if (type == 1)
  {
    drawPixelPet16(cx, cy, DOG_PIXEL_16, scale,
                   TFT_WHITE, tft.color565(200, 205, 215), TFT_WHITE);
  }
  else if (type == 2)
  {
    drawPixelPet16(cx, cy, LIFTER_PIXEL_16, scale,
                   tft.color565(245, 196, 168), tft.color565(185, 45, 55), TFT_WHITE);
  }
  else
  {
    drawPixelPet16(cx, cy, CAT_PIXEL_16, scale,
                   tft.color565(155, 102, 58), tft.color565(225, 165, 130), TFT_YELLOW);
  }

  if (myPet.ownedItem > 0 && state != "EAT")
  {
    int itemX = cx + 42;
    int itemY = cy + 12 + ((frame % 2 == 0) ? 0 : -2);
    if (myPet.ownedItem == 1)
    {
      drawPixelSprite8(itemX, itemY, BELL_PIXEL_8, 3, TFT_GOLD, TFT_YELLOW);
    }
    else if (myPet.ownedItem == 2)
    {
      drawPixelSprite8(itemX, itemY, BALL_PIXEL_8, 3, TFT_CYAN, TFT_WHITE);
    }
    else if (myPet.ownedItem == 3)
    {
      drawPixelSprite8(itemX, itemY, DUMBELL_PIXEL_8, 3, TFT_SILVER, TFT_RED);
    }
    else if (myPet.ownedItem == 4)
    {
      drawPixelSprite8(itemX, itemY, TREADMILL_PIXEL_8, 3, TFT_LIGHTGREY, TFT_CYAN);
    }
  }

  if (state == "EAT")
  {
    drawEatingFoodAnimation(cx, cy, frame);
  }

  if (state == "PET")
  {
    canvas.fillRect(cx - 36, cy - 36 - (frame * 3), 8, 8, TFT_RED);
    canvas.fillRect(cx + 28, cy - 32 - (frame * 3), 8, 8, TFT_RED);
  }
}

void drawProgressBar(int x, int y, int w, int h, int val, uint16_t color, String label)
{
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(1);
  canvas.setCursor(x, y - 11);
  canvas.print(label);
  canvas.drawRoundRect(x, y, w, h, 4, TFT_WHITE);
  int fillW = map(constrain(val, 0, 100), 0, 100, 0, w - 4);
  if (fillW > 0)
    canvas.fillRoundRect(x + 2, y + 2, fillW, h - 4, 2, color);
}

void drawPageDots(int activeIdx, int yPos)
{
  int xs[3] = {104, 120, 136};
  for (int i = 0; i < 3; i++)
  {
    canvas.fillCircle(xs[i], yPos, (i == activeIdx) ? 4 : 3, (i == activeIdx) ? TFT_WHITE : TFT_DARKGREY);
  }
}

void renderActionsPage()
{
  canvas.fillScreen(tft.color565(26, 31, 42));

  canvas.setTextColor(TFT_CYAN);
  canvas.setTextSize(2);
  canvas.setCursor(56, 12);
  canvas.print("ACTIONS");

  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.setTextSize(1);
  canvas.setCursor(22, 34);
  canvas.printf("%s H:%d%% <3:%d%% $%d", myPet.name, myPet.hunger, myPet.happiness, myPet.coins);

  // 1. FEED
  canvas.fillRoundRect(25, 48, 190, 36, 10, tft.color565(210, 110, 40));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(2);
  canvas.setCursor(92, 58);
  canvas.print("FEED");

  // 2. PLAY（選了舉重角色 type == 2 時顯示 WORKOUT）
  canvas.fillRoundRect(25, 90, 190, 36, 10, tft.color565(60, 150, 90));
  if (myPet.type == 2)
  {
    canvas.setCursor(74, 100);
    canvas.print("WORKOUT");
  }
  else
  {
    canvas.setCursor(92, 100);
    canvas.print("PLAY");
  }

  // 3. ITEM
  canvas.fillRoundRect(25, 132, 190, 36, 10, tft.color565(155, 95, 195));
  canvas.setCursor(92, 142);
  canvas.print("ITEM");

  // 4. VISIT
  canvas.fillRoundRect(25, 174, 190, 36, 10, tft.color565(60, 110, 200));
  canvas.setCursor(86, 184);
  canvas.print("VISIT");

  canvas.setTextSize(1);
  canvas.setTextColor(tft.color565(150, 170, 200));
  canvas.setCursor(16, 224);
  canvas.print("-> MAIN");
  canvas.setCursor(132, 224);
  canvas.print("SETTING <-");

  drawPageDots(2, 252);
}

void renderFeedSelectPage()
{
  canvas.fillScreen(tft.color565(28, 30, 40));

  canvas.setTextColor(TFT_ORANGE);
  canvas.setTextSize(2);
  canvas.setCursor(44, 16);
  canvas.print("CHOOSE FOOD");

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.setCursor(54, 42);
  canvas.printf("HUNGER: %d%%  HEART: %d%%", myPet.hunger, myPet.happiness);

  // BONE
  canvas.fillRoundRect(25, 62, 190, 42, 10, tft.color565(95, 95, 110));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(2);
  canvas.setCursor(42, 75);
  canvas.print("BONE");
  canvas.setTextSize(1);
  canvas.setCursor(145, 79);
  canvas.print("+15 HUNGER");

  // FISH
  canvas.fillRoundRect(25, 112, 190, 42, 10, tft.color565(45, 110, 155));
  canvas.setTextSize(2);
  canvas.setCursor(42, 125);
  canvas.print("FISH");
  canvas.setTextSize(1);
  canvas.setCursor(132, 129);
  canvas.print("+20 H / +5 <3");

  // MEAT
  canvas.fillRoundRect(25, 162, 190, 42, 10, tft.color565(165, 70, 65));
  canvas.setTextSize(2);
  canvas.setCursor(42, 175);
  canvas.print("MEAT");
  canvas.setTextSize(1);
  canvas.setCursor(132, 179);
  canvas.print("+30 H / +10 <3");

  // BACK
  canvas.fillRoundRect(65, 216, 110, 38, 10, tft.color565(70, 75, 90));
  canvas.setTextSize(2);
  canvas.setCursor(92, 227);
  canvas.print("BACK");
}

void renderItemSelectPage()
{
  canvas.fillScreen(tft.color565(28, 26, 40));

  bool isHuman = (myPet.type == 2);

  canvas.setTextColor(TFT_MAGENTA);
  canvas.setTextSize(2);
  canvas.setCursor(isHuman ? 44 : 40, 14);
  canvas.print(isHuman ? "GYM ITEMS" : "TOY ITEMS");

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(24, 40);
  canvas.printf("COINS: $%d   OWNED: %d", myPet.coins, myPet.ownedItem);

  const char *item1Name = isHuman ? "DUMBELL" : "BELL";
  const char *item1Cost = isHuman ? "$600" : "$300";
  const char *item2Name = isHuman ? "TREADMILL" : "BALL";
  const char *item2Cost = isHuman ? "$1200" : "$500";

  // 選項 1
  canvas.fillRoundRect(20, 64, 200, 52, 10, tft.color565(65, 75, 105));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(2);
  canvas.setCursor(32, 82);
  canvas.print(item1Name);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(154, 82);
  canvas.print(item1Cost);

  // 選項 2
  canvas.fillRoundRect(20, 126, 200, 52, 10, tft.color565(65, 95, 85));
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(32, 144);
  canvas.print(item2Name);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(142, 144);
  canvas.print(item2Cost);

  // BACK
  canvas.fillRoundRect(65, 204, 110, 40, 10, tft.color565(70, 75, 90));
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(92, 216);
  canvas.print("BACK");
}

void renderSettingsPage()
{
  canvas.fillScreen(tft.color565(22, 26, 36));

  canvas.setTextColor(TFT_CYAN);
  canvas.setTextSize(2);
  canvas.setCursor(34, 8);
  canvas.print("SETTINGS");

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(16, 28);
  canvas.printf("STATUS: %s", wifiStatusMsg.c_str());

  // DETECT WI-FI
  canvas.fillRoundRect(16, 40, 120, 26, 6, tft.color565(45, 95, 165));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(1);
  canvas.setCursor(26, 49);
  canvas.print("DETECT WI-FI");

  // CONNECT
  canvas.fillRoundRect(144, 40, 80, 26, 6, tft.color565(45, 145, 85));
  canvas.setCursor(160, 49);
  canvas.print("CONNECT");

  // SSID 清單
  canvas.drawRoundRect(16, 72, 208, 60, 6, tft.color565(65, 75, 100));
  if (scannedCount == 0)
  {
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.setCursor(24, 96);
    if (strlen(wifiSsid) > 0)
    {
      canvas.printf("SAVED: %s", wifiSsid);
    }
    else
    {
      canvas.print("Tap DETECT WI-FI to scan");
    }
  }
  else
  {
    int showMax = min(scannedCount, 3);
    for (int i = 0; i < showMax; i++)
    {
      int ry = 76 + i * 18;
      bool active = (i == selectedSsidIdx);
      if (active)
      {
        canvas.fillRoundRect(20, ry - 2, 200, 16, 4, tft.color565(55, 70, 105));
      }
      canvas.setTextColor(active ? TFT_YELLOW : TFT_WHITE);
      canvas.setCursor(24, ry + 1);
      String shortSsid = scannedSSIDs[i];
      if (shortSsid.length() > 16)
      {
        shortSsid = shortSsid.substring(0, 15) + ".";
      }
      canvas.printf("%s %d", shortSsid.c_str(), scannedRSSIs[i]);
    }
  }

  // 密碼列
  uint16_t passBoxCol = editingPassword ? TFT_YELLOW : tft.color565(80, 90, 115);
  canvas.drawRoundRect(16, 136, 208, 28, 6, passBoxCol);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.setCursor(22, 140);
  canvas.print("PASS (TAP TO EDIT):");

  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(22, 152);
  if (strlen(wifiPassword) == 0)
  {
    canvas.print("(empty)");
  }
  else
  {
    String shownPass = String(wifiPassword);
    if (shownPass.length() > 22)
    {
      shownPass = shownPass.substring(shownPass.length() - 22);
    }
    canvas.print(shownPass);
  }

  // 密碼字元編輯控制列
  int btnY = 168;
  int btnH = 26;
  canvas.fillRoundRect(16, btnY, 50, btnH, 5, tft.color565(65, 75, 95));
  canvas.setCursor(23, btnY + 9);
  canvas.print("CHAR+");

  canvas.fillRoundRect(70, btnY, 48, btnH, 5, tft.color565(65, 75, 95));
  canvas.setCursor(80, btnY + 9);
  canvas.print("NEXT");

  canvas.fillRoundRect(122, btnY, 46, btnH, 5, tft.color565(135, 75, 45));
  canvas.setCursor(135, btnY + 9);
  canvas.print("DEL");

  canvas.fillRoundRect(172, btnY, 52, btnH, 5, tft.color565(120, 45, 55));
  canvas.setCursor(181, btnY + 9);
  canvas.print("CLEAR");

  // RESET PET 按鈕（二次確認）
  uint16_t resetCol = confirmResetPet ? TFT_RED : tft.color565(140, 45, 55);
  canvas.fillRoundRect(16, 200, 208, 24, 6, resetCol);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(confirmResetPet ? 64 : 82, 208);
  canvas.print(confirmResetPet ? "SURE? TAP AGAIN" : "RESET PET");

  // 底部返回提示
  canvas.setTextColor(tft.color565(150, 170, 200));
  canvas.setCursor(16, 232);
  canvas.print("-> SWIPE RIGHT BACK TO ACTIONS");
}

void renderUI()
{
  if (currentState == STATE_ACTIONS)
  {
    renderActionsPage();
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
  if (currentState == STATE_SETTINGS)
  {
    renderSettingsPage();
    canvas.pushSprite(0, 0);
    return;
  }

  canvas.fillScreen(tft.color565(30, 34, 45));

  if (currentState == STATE_SELECT)
  {
    canvas.setTextColor(TFT_YELLOW);
    canvas.setTextSize(2);
    canvas.setCursor(38, 22);
    canvas.print("CHOOSE PET!");

    const char *types[3] = {"CAT", "DOG", "LIFTER"};
    for (int i = 0; i < 3; i++)
    {
      int bx = 25, by = 66 + i * 62;
      canvas.fillRoundRect(bx, by, 190, 50, 12, tft.color565(60, 70, 95));
      canvas.drawRoundRect(bx, by, 190, 50, 12, TFT_WHITE);
      canvas.setTextColor(TFT_WHITE);
      canvas.setCursor(i == 2 ? (bx + 56) : (bx + 72), by + 17);
      canvas.print(types[i]);
    }
  }
  else if (currentState == STATE_RENAME)
  {
    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(45, 25);
    canvas.print("PET NAME:");

    for (int i = 0; i < 6; i++)
    {
      int cx = 25 + i * 32;
      uint16_t boxCol = (i == nameCharIdx) ? TFT_YELLOW : TFT_DARKGREY;
      canvas.drawRoundRect(cx, 65, 28, 38, 6, boxCol);
      canvas.setTextColor(TFT_WHITE);
      canvas.setCursor(cx + 8, 76);
      canvas.print(myPet.name[i] ? myPet.name[i] : '_');
    }

    canvas.fillRoundRect(20, 130, 90, 45, 8, tft.color565(70, 80, 100));
    canvas.setCursor(35, 145);
    canvas.print("CHAR +");

    canvas.fillRoundRect(130, 130, 90, 45, 8, tft.color565(70, 80, 100));
    canvas.setCursor(148, 145);
    canvas.print("NEXT >");

    canvas.fillRoundRect(50, 200, 140, 48, 12, TFT_DARKGREEN);
    canvas.setCursor(92, 216);
    canvas.print("DONE");
  }
  else if (currentState == STATE_MAIN)
  {
    canvas.fillRoundRect(55, 12, 130, 26, 10, tft.color565(50, 55, 75));
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(2);
    canvas.setCursor(72, 17);
    canvas.print(myPet.name);

    drawProgressBar(20, 55, 92, 12, myPet.hunger, TFT_ORANGE, "HUNGER");
    drawProgressBar(128, 55, 92, 12, myPet.happiness, TFT_PINK, "HEART");

    drawPetCharacter(110, 148, myPet.type, currentAction, animFrame);

    canvas.setTextSize(1);
    canvas.setTextColor(tft.color565(150, 160, 180));
    canvas.setCursor(18, 224);
    canvas.print("-> CLOCK");
    canvas.setCursor(154, 224);
    canvas.print("MENU <-");

    drawPageDots(1, 252);
  }
  else if (currentState == STATE_VISIT)
  {
    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(35, 20);
    canvas.print("FRIEND PLAY!");

    if (friendFound && (millis() - lastFriendSeen < 5000))
    {
      drawPetCharacter(68, 145, myPet.type, "PLAY", animFrame);
      drawPetCharacter(172, 145, friendPet.type, "PLAY", animFrame + 1);

      canvas.setTextSize(1);
      canvas.setTextColor(TFT_WHITE);
      canvas.setCursor(45, 190);
      canvas.print(myPet.name);
      canvas.setCursor(150, 190);
      canvas.print(friendPet.name);
    }
    else
    {
      canvas.setTextSize(1);
      canvas.setTextColor(TFT_LIGHTGREY);
      canvas.setCursor(48, 130);
      canvas.print("Searching nearby friend...");
      drawPetCharacter(120, 165, myPet.type, "IDLE", animFrame);
    }

    canvas.fillRoundRect(60, 220, 120, 42, 10, TFT_MAROON);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(92, 233);
    canvas.print("BACK");
  }

  canvas.pushSprite(0, 0);
}

// ==========================================
// 9. 觸控手勢與各頁面操作
// ==========================================
void handleSettingsTouch(uint16_t tx, uint16_t ty, bool isNewPress)
{
  if (!isNewPress)
    return;

  // 點擊 RESET PET 按鈕區（二次確認）
  if (ty >= 200 && ty <= 224 && tx >= 16 && tx <= 224)
  {
    if (!confirmResetPet)
    {
      confirmResetPet = true;
      editingPassword = false;
    }
    else
    {
      resetPetData();
    }
    return;
  }

  confirmResetPet = false;

  if (ty >= 40 && ty <= 66 && tx >= 16 && tx <= 136)
  {
    scanNearbyWiFi();
    return;
  }

  if (ty >= 40 && ty <= 66 && tx >= 144 && tx <= 224)
  {
    editingPassword = false;
    connectAndSyncNTP(7000);
    return;
  }

  if (ty >= 72 && ty <= 132 && scannedCount > 0)
  {
    int idx = (ty - 74) / 18;
    if (idx >= 0 && idx < min(scannedCount, 3))
    {
      selectedSsidIdx = idx;
      strncpy(wifiSsid, scannedSSIDs[idx].c_str(), sizeof(wifiSsid) - 1);
      wifiSsid[sizeof(wifiSsid) - 1] = '\0';
      wifiStatusMsg = "SELECTED";
    }
    return;
  }

  if (ty >= 136 && ty <= 164 && tx >= 16 && tx <= 224)
  {
    editingPassword = true;
    size_t len = strlen(wifiPassword);
    editPassIdx = (len > 0) ? (int)(len - 1) : 0;
    return;
  }

  if (ty >= 168 && ty <= 194)
  {
    size_t len = strlen(wifiPassword);
    int charsetLen = (int)strlen(passCharset);

    if (tx >= 16 && tx <= 66)
    {
      if (!editingPassword)
      {
        editingPassword = true;
        editPassIdx = (len > 0) ? (int)(len - 1) : 0;
      }
      if (len == 0)
      {
        wifiPassword[0] = passCharset[editCharIdx];
        wifiPassword[1] = '\0';
        editPassIdx = 0;
      }
      else
      {
        char cur = wifiPassword[editPassIdx];
        const char *pos = strchr(passCharset, cur);
        int nextIdx = (pos == NULL) ? editCharIdx : (((int)(pos - passCharset) + 1) % charsetLen);
        editCharIdx = nextIdx;
        wifiPassword[editPassIdx] = passCharset[nextIdx];
      }
    }
    else if (tx >= 70 && tx <= 118)
    {
      editingPassword = true;
      if (len < sizeof(wifiPassword) - 1)
      {
        wifiPassword[len] = passCharset[editCharIdx];
        wifiPassword[len + 1] = '\0';
        editPassIdx = (int)len;
      }
    }
    else if (tx >= 122 && tx <= 168)
    {
      editingPassword = true;
      if (len > 0)
      {
        wifiPassword[len - 1] = '\0';
        editPassIdx = (len >= 2) ? (int)(len - 2) : 0;
      }
    }
    else if (tx >= 172 && tx <= 224)
    {
      wifiPassword[0] = '\0';
      editPassIdx = 0;
      editCharIdx = 0;
    }
  }
}

void handleTouch()
{
  uint16_t tx, ty;
  bool touching = tft.getTouch(&tx, &ty);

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

      if (currentState == STATE_SELECT)
      {
        for (int i = 0; i < 3; i++)
        {
          if (ty > 66 + i * 62 && ty < 116 + i * 62)
          {
            myPet.type = i;
            memset(myPet.name, 0, sizeof(myPet.name));
            strcpy(myPet.name, "MOCHI ");
            nameCharIdx = 0;
            currentState = STATE_RENAME;
          }
        }
      }
      else if (currentState == STATE_RENAME)
      {
        if (ty > 130 && ty < 175)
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
        else if (ty > 200 && ty < 248)
        {
          savePet();
          currentState = STATE_MAIN;
        }
      }
      else if (currentState == STATE_MAIN)
      {
        if (ty < 45)
        {
          nameCharIdx = 0;
          currentState = STATE_RENAME;
        }
      }
      else if (currentState == STATE_ACTIONS)
      {
        if (tx > 25 && tx < 215)
        {
          if (ty > 48 && ty < 84)
          {
            currentState = STATE_FEED_SELECT;
          }
          else if (ty > 90 && ty < 126)
          {
            myPet.happiness = min(100, myPet.happiness + 15);
            myPet.hunger = max(0, myPet.hunger - 5);
            currentAction = "PLAY";
            actionEndTime = millis() + 2000;
            savePet();
            currentState = STATE_MAIN;
          }
          else if (ty > 132 && ty < 168)
          {
            currentState = STATE_ITEM_SELECT;
          }
          else if (ty > 174 && ty < 210)
          {
            currentState = STATE_VISIT;
            friendFound = false;
          }
        }
      }
      else if (currentState == STATE_FEED_SELECT)
      {
        if (tx > 25 && tx < 215)
        {
          if (ty > 62 && ty < 104)
          {
            selectedFoodType = 0;
            myPet.hunger = min(100, myPet.hunger + 15);
          }
          else if (ty > 112 && ty < 154)
          {
            selectedFoodType = 1;
            myPet.hunger = min(100, myPet.hunger + 20);
            myPet.happiness = min(100, myPet.happiness + 5);
          }
          else if (ty > 162 && ty < 204)
          {
            selectedFoodType = 2;
            myPet.hunger = min(100, myPet.hunger + 30);
            myPet.happiness = min(100, myPet.happiness + 10);
          }
          else
          {
            return;
          }

          currentAction = "EAT";
          actionEndTime = millis() + 3000;
          lastAnimTime = millis();
          animFrame = 0;
          savePet();
          currentState = STATE_MAIN;
        }
        else if (ty > 212 && ty < 258)
        {
          currentState = STATE_ACTIONS;
        }
      }
      else if (currentState == STATE_ITEM_SELECT)
      {
        bool isHuman = (myPet.type == 2);
        int cost1 = isHuman ? 600 : 300;
        int cost2 = isHuman ? 1200 : 500;
        int id1 = isHuman ? 3 : 1;
        int id2 = isHuman ? 4 : 2;

        if (tx > 20 && tx < 220)
        {
          if (ty > 64 && ty < 116 && myPet.coins >= cost1)
          {
            myPet.coins -= cost1;
            myPet.ownedItem = id1;
            myPet.happiness = min(100, myPet.happiness + 10);
            savePet();
            currentState = STATE_MAIN;
          }
          else if (ty > 126 && ty < 178 && myPet.coins >= cost2)
          {
            myPet.coins -= cost2;
            myPet.ownedItem = id2;
            myPet.happiness = min(100, myPet.happiness + 15);
            savePet();
            currentState = STATE_MAIN;
          }
        }
        if (ty > 200 && ty < 248)
        {
          currentState = STATE_ACTIONS;
        }
      }
      else if (currentState == STATE_SETTINGS)
      {
        handleSettingsTouch(tx, ty, true);
      }
      else if (currentState == STATE_VISIT)
      {
        if (ty > 215)
        {
          currentState = STATE_ACTIONS;
        }
      }
    }
    else
    {
      int dx = (int)tx - (int)touchStartX;
      int dy = (int)ty - (int)touchStartY;

      if (!swipeHandled && abs(dx) > 55 && abs(dx) > abs(dy) * 1.5)
      {
        if (dx > 0)
        {
          if (currentState == STATE_MAIN)
          {
            currentState = STATE_LV_UI;
            lv_obj_invalidate(lv_scr_act());
            swipeHandled = true;
            petDistance = 0;
          }
          else if (currentState == STATE_ACTIONS)
          {
            currentState = STATE_MAIN;
            swipeHandled = true;
          }
          else if (currentState == STATE_SETTINGS)
          {
            editingPassword = false;
            confirmResetPet = false;
            currentState = STATE_ACTIONS;
            swipeHandled = true;
          }
        }
        else if (dx < 0)
        {
          if (currentState == STATE_MAIN)
          {
            currentState = STATE_ACTIONS;
            swipeHandled = true;
            petDistance = 0;
          }
          else if (currentState == STATE_ACTIONS)
          {
            currentState = STATE_SETTINGS;
            confirmResetPet = false;
            swipeHandled = true;
          }
          else if (currentState == STATE_LV_UI)
          {
            currentState = STATE_MAIN;
            swipeHandled = true;
          }
        }
      }
      else if (!swipeHandled && currentState == STATE_MAIN && ty > 75 && ty < 205)
      {
        int dist = abs((int)tx - (int)lastTouchX) + abs((int)ty - (int)lastTouchY);
        petDistance += dist;
        if (petDistance > 95)
        {
          petDistance = 0;
          myPet.happiness = min(100, myPet.happiness + 5);
          currentAction = "PET";
          actionEndTime = millis() + 1200;
          savePet();
        }
      }
    }
    lastTouchX = tx;
    lastTouchY = ty;
  }
  else
  {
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
  initWiFiAndNTP(8000);
  initESPNow();
  lastActivityTime = millis();
}

void loop()
{
  unsigned long now = millis();

  handleTouch();
  checkPeriodicNTPSync(now);

  if (!isSleeping && currentState != STATE_VISIT && (now - lastActivityTime >= IDLE_TIMEOUT_MS))
  {
    enterSleepMode();
    return;
  }

  if (isSleeping)
  {
    delay(50);
    return;
  }

  if (currentState == STATE_LV_UI)
  {
    int hh = 12, mm = 0, ss = 0, day = 0;
    readCurrentLocalTime(hh, mm, ss, day, now);

    updateSquareLineClockUI(hh, mm, ss, day, myPet.name, myPet.hunger, myPet.happiness);
    lv_timer_handler();
    delay(5);
    return;
  }

  if (now - lastAnimTime > 300)
  {
    lastAnimTime = now;
    animFrame = (animFrame + 1) % 4;

    if (currentState == STATE_VISIT)
    {
      broadcastMyPet();
      if (friendFound && (now - lastFriendSeen < 3000))
      {
        myPet.happiness = min(100, myPet.happiness + 1);
      }
    }
  }

  if (currentAction != "IDLE" && now > actionEndTime)
  {
    currentAction = "IDLE";
  }

  if (now - lastDecayTime > 30000)
  {
    lastDecayTime = now;
    if (currentState == STATE_MAIN || currentState == STATE_LV_UI ||
        currentState == STATE_ACTIONS || currentState == STATE_FEED_SELECT ||
        currentState == STATE_ITEM_SELECT || currentState == STATE_SETTINGS)
    {
      myPet.hunger = max(0, myPet.hunger - 1);
      myPet.happiness = max(0, myPet.happiness - 1);
      savePet();
    }
  }

  renderUI();
  delay(20);
}