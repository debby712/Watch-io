#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <NimBLEDevice.h>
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

// ==========================================
// 0. NimBLE 服務、時間對時與串門子設定
// ==========================================
static const char *BLE_DEVICE_NAME = "MOCHI_WATCH";
static const char *TIME_SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *TIME_CHAR_UUID = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const uint16_t PET_MFG_ID = 0x0999;
static const long TZ_OFFSET_SEC = 8 * 3600; // UTC+8

String bleStatusMsg = "BLE INIT";
bool bleConnected = false;
bool bleTimeSynced = false;
bool bleScanBusy = false;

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
// 2. 頁面狀態、Pixel Art 背景陣列與共用全域變數
// ==========================================
enum ScreenState
{
  STATE_SELECT,
  STATE_RENAME,
  STATE_LV_UI,
  STATE_MAIN,
  STATE_ACTIONS,
  STATE_FEED_SELECT,
  STATE_ITEM_SELECT,
  STATE_PLAY_ITEM_SELECT,
  STATE_SETTINGS,
  STATE_VISIT
};
ScreenState currentState = STATE_SELECT;

// 240x280 RGB565 Pixel Art 背景陣列（請於獨立標頭檔/原始檔定義 pixelArtBg240x280）
// extern const uint16_t pixelArtBg240x280[240 * 280];
#include "pixel_bg.h"
#include "sprites.h"
#include "ui_cards.h"
#include "evolution.h"
#include "animations.h"

struct PetBeaconPayload
{
  uint8_t type;
  uint8_t stage;
  uint8_t hunger;
  uint8_t happiness;
  char name[12];
};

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
unsigned long lastStageCheckTime = 0;
unsigned long elapsedStageMs = 0;
unsigned long lastAnimTime = 0;
unsigned long lastLvTickTime = 0;
unsigned long lastBleAdvUpdate = 0;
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

static lv_obj_t *hourHandObj = nullptr;
static lv_obj_t *minHandObj = nullptr;
static lv_obj_t *secHandObj = nullptr;
static lv_point_t hourPts[2];
static lv_point_t minPts[2];
static lv_point_t secPts[2];

static bool mainScreenDirty = true;
static int lastRenderedAnimFrame = -1;
static String lastRenderedAction = "";
static int lastRenderedHunger = -1;
static int lastRenderedHappy = -1;
static int lastRenderedCoins = -1;
static int lastRenderedStage = -1;

static NimBLEAdvertising *pAdvertising = nullptr;
static NimBLEScan *pBLEScan = nullptr;

// ==========================================
// 3. 函式原型宣告
// ==========================================
void applyUnixEpochUTC8(uint32_t epochSec);
bool readCurrentLocalTime(int &hh, int &mm, int &ss, int &day, unsigned long now);
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p);
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data);
void pumpLVGLTicks();
void initAnalogHandsOnLVUI();
void updateAnalogClockLVUI(int hh, int mm, int ss);
void initSquareLineUI();
void updateSquareLineClockUI(int hh, int mm, int ss, int day, const char *petName, int hunger, int happy);
void markMainScreenDirty();
void renderPetOnSquareLineScreen();
const char *getItemName(int itemId);
int getItemCost(int itemId);
bool hasItemInBag(int itemId);
bool addItemToBag(int itemId);
int countBagItems();
const char *getFoodName(int foodId);
int getFoodCost(int foodId);
int getFoodHungerGain(int foodId);
int getFoodHappyGain(int foodId);
void startPlayOrWorkout(int itemId);
void savePet();
void loadPet();
void resetPetData();
void enterSleepMode();
void wakeUpFromSleep();
void updateBLEAdvertisingPayload();
void initBLE();
void scanNearbyBLEFriends();
void drawPageDots(int activeIdx, int yPos);
void renderActionsPage();
void renderSettingsPage();
void renderUI();
void handleSettingsTouch(uint16_t tx, uint16_t ty, bool isNewPress);
void handleTouch();

// ==========================================
// 4. NimBLE 連線、對時與串門子邏輯
// ==========================================
void applyUnixEpochUTC8(uint32_t epochSec)
{
  if (epochSec < 1700000000UL)
    return;
  struct timeval tv;
  tv.tv_sec = (time_t)(epochSec + TZ_OFFSET_SEC);
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
  bleTimeSynced = true;
  bleStatusMsg = "TIME SYNCED";
}

bool readCurrentLocalTime(int &hh, int &mm, int &ss, int &day, unsigned long now)
{
  if (bleTimeSynced)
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

class WatchServerCallbacks : public NimBLEServerCallbacks
{
  void onConnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo) override
  {
    (void)pServer;
    (void)connInfo;
    bleConnected = true;
    bleStatusMsg = "CONNECTED";
  }

  void onDisconnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo, int reason) override
  {
    (void)pServer;
    (void)connInfo;
    (void)reason;
    bleConnected = false;
    bleStatusMsg = bleTimeSynced ? "TIME SYNCED" : "ADVERTISING";
    if (pAdvertising != nullptr)
    {
      pAdvertising->start();
    }
  }
};

class TimeWriteCallbacks : public NimBLECharacteristicCallbacks
{
  void onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &connInfo) override
  {
    (void)connInfo;
    std::string val = std::string(pCharacteristic->getValue());
    if (val.empty())
      return;

    uint32_t epoch = 0;
    if (val.size() >= 10 && isdigit((unsigned char)val[0]))
    {
      String s = String(val.c_str()).substring(0, 10);
      epoch = (uint32_t)strtoul(s.c_str(), nullptr, 10);
    }
    else if (val.size() >= 4)
    {
      memcpy(&epoch, val.data(), sizeof(uint32_t));
    }

    if (epoch > 0)
    {
      applyUnixEpochUTC8(epoch);
    }
  }
};

class FriendScanCallbacks : public NimBLEScanCallbacks
{
  void onResult(const NimBLEAdvertisedDevice *advertisedDevice) override
  {
    if (advertisedDevice == nullptr || !advertisedDevice->haveManufacturerData())
      return;
    std::string mfg = advertisedDevice->getManufacturerData();
    if (mfg.size() < 2 + sizeof(PetBeaconPayload))
      return;

    uint16_t mfgId = (uint8_t)mfg[0] | ((uint16_t)(uint8_t)mfg[1] << 8);
    if (mfgId != PET_MFG_ID)
      return;

    PetBeaconPayload payload;
    memcpy(&payload, mfg.data() + 2, sizeof(PetBeaconPayload));

    if (String(payload.name) == String(myPet.name) && payload.type == myPet.type)
    {
      return;
    }

    friendPet.initialized = true;
    friendPet.type = payload.type;
    friendPet.stage = constrain((int)payload.stage, 0, MAX_STAGE);
    friendPet.hunger = payload.hunger;
    friendPet.happiness = payload.happiness;
    strncpy(friendPet.name, payload.name, sizeof(friendPet.name) - 1);
    friendPet.name[sizeof(friendPet.name) - 1] = '\0';

    friendFound = true;
    lastFriendSeen = millis();
  }
};

void updateBLEAdvertisingPayload()
{
  if (pAdvertising == nullptr)
    return;

  PetBeaconPayload payload = {};
  payload.type = (uint8_t)myPet.type;
  payload.stage = (uint8_t)constrain(myPet.stage, 0, MAX_STAGE);
  payload.hunger = (uint8_t)constrain(myPet.hunger, 0, 100);
  payload.happiness = (uint8_t)constrain(myPet.happiness, 0, 100);
  strncpy(payload.name, myPet.name, sizeof(payload.name) - 1);

  std::string mfgData;
  mfgData.push_back((char)(PET_MFG_ID & 0xFF));
  mfgData.push_back((char)((PET_MFG_ID >> 8) & 0xFF));
  mfgData.append((const char *)&payload, sizeof(PetBeaconPayload));

  NimBLEAdvertisementData advData;
  advData.setManufacturerData(mfgData);

  NimBLEAdvertisementData scanRespData;
  scanRespData.setName(BLE_DEVICE_NAME);

  pAdvertising->setAdvertisementData(advData);
  pAdvertising->setScanResponseData(scanRespData);
}

void initBLE()
{
  NimBLEDevice::init(BLE_DEVICE_NAME);
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);
  NimBLEServer *pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new WatchServerCallbacks());

  NimBLEService *pService = pServer->createService(TIME_SERVICE_UUID);
  NimBLECharacteristic *pTimeChar = pService->createCharacteristic(
      TIME_CHAR_UUID,
      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  pTimeChar->setCallbacks(new TimeWriteCallbacks());

  pAdvertising = NimBLEDevice::getAdvertising();
  pAdvertising->enableScanResponse(true);
  updateBLEAdvertisingPayload();
  pAdvertising->start();

  pBLEScan = NimBLEDevice::getScan();
  pBLEScan->setScanCallbacks(new FriendScanCallbacks(), false);
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(80);

  bleStatusMsg = "ADVERTISING";
  lastBleAdvUpdate = millis();
}

void scanNearbyBLEFriends()
{
  if (pBLEScan == nullptr || bleScanBusy)
    return;
  bleScanBusy = true;
  if (pAdvertising != nullptr)
    pAdvertising->stop();
  pBLEScan->start(1000, /*isContinue=*/false);
  pBLEScan->clearResults();
  if (pAdvertising != nullptr)
    pAdvertising->start();
  bleScanBusy = false;
}

// ==========================================
// 5. LVGL 8.x 驅動、錶面與 STATE_MAIN Pixel Art 合成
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

static void setHandPoints(lv_point_t pts[2], int cx, int cy, int length, float angleDeg)
{
  float rad = angleDeg * 0.01745329f;
  pts[0].x = cx;
  pts[0].y = cy;
  pts[1].x = cx + (int)(sinf(rad) * length);
  pts[1].y = cy - (int)(cosf(rad) * length);
}

void initAnalogHandsOnLVUI()
{
  lv_obj_t *parent = (ui_WatchScreen != nullptr) ? ui_WatchScreen : lv_scr_act();
  if (parent == nullptr)
    return;

  lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);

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

void markMainScreenDirty()
{
  mainScreenDirty = true;
}

void renderPetOnSquareLineScreen()
{
  pumpLVGLTicks();

  bool stateChanged =
      mainScreenDirty ||
      (animFrame != lastRenderedAnimFrame) ||
      (currentAction != lastRenderedAction) ||
      (myPet.hunger != lastRenderedHunger) ||
      (myPet.happiness != lastRenderedHappy) ||
      (myPet.coins != lastRenderedCoins) ||
      (myPet.stage != lastRenderedStage);

  if (!stateChanged)
  {
    return;
  }

  // 1. 先在 canvas 畫出完整的 240x280 Pixel Art 背景陣列
  canvas.pushImage(0, 0, 240, 280, pixelArtBg240x280);

  // 2. 在同一張 canvas 上疊加狀態資訊與動物角色
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(20, 12);
  canvas.printf("%s $%d", myPet.name, myPet.coins);

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(20, 36);
  canvas.printf("LV:%s  H:%d%%  HP:%d%%",
                getStageLabel(myPet.type, myPet.stage), myPet.hunger, myPet.happiness);

  drawPetCharacter(120, 152, myPet.type, currentAction, animFrame);

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(18, 224);
  canvas.print("-> CLOCK");
  canvas.setCursor(154, 224);
  canvas.print("MENU <-");

  // 3. 整張合成畫面只呼叫一次 pushSprite 送到螢幕
  canvas.pushSprite(0, 0);

  mainScreenDirty = false;
  lastRenderedAnimFrame = animFrame;
  lastRenderedAction = currentAction;
  lastRenderedHunger = myPet.hunger;
  lastRenderedHappy = myPet.happiness;
  lastRenderedCoins = myPet.coins;
  lastRenderedStage = myPet.stage;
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

  if (ui_LblDate != nullptr)
  {
    lv_label_set_text(ui_LblDate, dayBuf);
  }

  (void)hh;
  (void)mm;
  (void)petName;
  (void)hunger;
  (void)happy;

  updateAnalogClockLVUI(hh, mm, ss);
}

// ==========================================
// 6. 永久道具、可重複食物、存檔、重置與休眠
// ==========================================
const char *getItemName(int itemId)
{
  switch (itemId)
  {
  case 1:
    return "BELL";
  case 2:
    return "BALL";
  case 3:
    return "DUMBELL";
  case 4:
    return "TREADMILL";
  default:
    return "NONE";
  }
}

int getItemCost(int itemId)
{
  switch (itemId)
  {
  case 1:
    return 300;
  case 2:
    return 500;
  case 3:
    return 600;
  case 4:
    return 1200;
  default:
    return 0;
  }
}

bool hasItemInBag(int itemId)
{
  for (int i = 0; i < MAX_BAG_ITEMS; i++)
  {
    if (myPet.bagItems[i] == itemId)
      return true;
  }
  return false;
}

bool addItemToBag(int itemId)
{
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
    if (myPet.bagItems[i] > 0)
      cnt++;
  }
  return cnt;
}

const char *getFoodName(int foodId)
{
  switch (foodId)
  {
  case 0:
    return "CAN";
  case 1:
    return "TREATS";
  case 2:
    return "PROTEIN";
  case 3:
    return "STEAK";
  default:
    return "FOOD";
  }
}

int getFoodCost(int foodId)
{
  switch (foodId)
  {
  case 0:
    return 120;
  case 1:
    return 200;
  case 2:
    return 180;
  case 3:
    return 320;
  default:
    return 100;
  }
}

int getFoodHungerGain(int foodId)
{
  switch (foodId)
  {
  case 0:
    return 20;
  case 1:
    return 25;
  case 2:
    return 18;
  case 3:
    return 35;
  default:
    return 15;
  }
}

int getFoodHappyGain(int foodId)
{
  switch (foodId)
  {
  case 0:
    return 5;
  case 1:
    return 12;
  case 2:
    return 8;
  case 3:
    return 15;
  default:
    return 0;
  }
}

void startPlayOrWorkout(int itemId)
{
  activePlayItem = itemId;
  myPet.happiness = min(100, myPet.happiness + (itemId > 0 ? 20 : 15));
  myPet.hunger = max(0, myPet.hunger - (itemId > 0 ? 8 : 5));
  currentAction = "PLAY";
  actionEndTime = millis() + 2600;
  lastAnimTime = millis();
  animFrame = 0;
  savePet();
  markMainScreenDirty();
  currentState = STATE_MAIN;
}

void savePet()
{
  prefs.begin("tamagotchi", false);
  prefs.putBool("init", true);
  prefs.putInt("type", myPet.type);
  prefs.putInt("stage", myPet.stage);
  prefs.putString("name", myPet.name);
  prefs.putInt("hunger", myPet.hunger);
  prefs.putInt("happy", myPet.happiness);
  prefs.putInt("coins", myPet.coins);
  prefs.putBytes("bag", myPet.bagItems, sizeof(myPet.bagItems));
  prefs.putBytes("foods", myPet.foodQty, sizeof(myPet.foodQty));
  prefs.end();
  updateBLEAdvertisingPayload();
}

void loadPet()
{
  prefs.begin("tamagotchi", true);
  myPet.initialized = prefs.getBool("init", false);
  if (myPet.initialized)
  {
    myPet.type = prefs.getInt("type", 0);
    myPet.stage = constrain(prefs.getInt("stage", 0), 0, MAX_STAGE);
    String n = prefs.getString("name", "MOCHI");
    strncpy(myPet.name, n.c_str(), sizeof(myPet.name));
    myPet.hunger = prefs.getInt("hunger", 80);
    myPet.happiness = prefs.getInt("happy", 80);
    myPet.coins = prefs.getInt("coins", 2000);

    memset(myPet.bagItems, 0, sizeof(myPet.bagItems));
    if (prefs.isKey("bag"))
    {
      prefs.getBytes("bag", myPet.bagItems, sizeof(myPet.bagItems));
    }

    memset(myPet.foodQty, 0, sizeof(myPet.foodQty));
    if (prefs.isKey("foods"))
    {
      prefs.getBytes("foods", myPet.foodQty, sizeof(myPet.foodQty));
    }

    markMainScreenDirty();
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
  myPet.stage = 0;
  memset(myPet.name, 0, sizeof(myPet.name));
  strcpy(myPet.name, "MOCHI");
  myPet.hunger = 80;
  myPet.happiness = 80;
  myPet.coins = 2000;
  memset(myPet.bagItems, 0, sizeof(myPet.bagItems));
  memset(myPet.foodQty, 0, sizeof(myPet.foodQty));

  activePlayItem = 0;
  lastBoughtSlotIdx = -1;
  elapsedStageMs = 0;
  currentAction = "IDLE";
  animFrame = 0;
  petDistance = 0;
  nameCharIdx = 0;
  confirmResetPet = false;

  updateBLEAdvertisingPayload();
  currentState = STATE_SELECT;
}

void enterSleepMode()
{
  if (isSleeping)
    return;
  activePlayItem = 0;
  lastBoughtSlotIdx = -1;
  savePet();
  isSleeping = true;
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
  lastStageCheckTime = millis();
  wakeIgnoreTouchUntil = millis() + 350;
  tft.setBrightness(200);
  lastLvTickTime = millis();
  markMainScreenDirty();
}

// ==========================================
// 7. 畫面渲染
// ==========================================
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
  canvas.setCursor(16, 34);
  canvas.printf("%s [%s] H:%d%% <3:%d%%",
                myPet.name, getStageLabel(myPet.type, myPet.stage),
                myPet.hunger, myPet.happiness);

  canvas.fillRoundRect(25, 48, 190, 36, 10, tft.color565(210, 110, 40));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(2);
  canvas.setCursor(92, 58);
  canvas.print("FEED");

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

  canvas.fillRoundRect(25, 132, 190, 36, 10, tft.color565(155, 95, 195));
  canvas.setCursor(92, 142);
  canvas.print("ITEM");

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

void renderSettingsPage()
{
  canvas.fillScreen(tft.color565(22, 26, 36));

  canvas.setTextColor(TFT_CYAN);
  canvas.setTextSize(2);
  canvas.setCursor(44, 14);
  canvas.print("BLE SETTINGS");

  canvas.drawRoundRect(16, 48, 208, 76, 8, tft.color565(65, 75, 105));
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.setCursor(26, 58);
  canvas.printf("DEVICE: %s", BLE_DEVICE_NAME);

  canvas.setTextColor(TFT_YELLOW);
  canvas.setCursor(26, 76);
  canvas.printf("STATUS: %s", bleStatusMsg.c_str());

  canvas.setTextColor(bleTimeSynced ? TFT_GREEN : TFT_ORANGE);
  canvas.setCursor(26, 94);
  canvas.print(bleTimeSynced ? "CLOCK: UTC+8 SYNCED" : "CLOCK: WRITE EPOCH VIA BLE");

  canvas.fillRoundRect(16, 138, 208, 38, 8, tft.color565(45, 105, 175));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(2);
  canvas.setCursor(38, 150);
  canvas.print("RESTART BLE");

  uint16_t resetCol = confirmResetPet ? TFT_RED : tft.color565(140, 45, 55);
  canvas.fillRoundRect(16, 188, 208, 34, 8, resetCol);
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(1);
  canvas.setCursor(confirmResetPet ? 64 : 84, 201);
  canvas.print(confirmResetPet ? "SURE? TAP AGAIN" : "RESET PET");

  canvas.setTextColor(tft.color565(150, 170, 200));
  canvas.setCursor(16, 236);
  canvas.print("-> SWIPE RIGHT BACK TO ACTIONS");
}

void renderUI()
{
  if (currentState == STATE_MAIN)
  {
    renderPetOnSquareLineScreen();
    return;
  }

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
  if (currentState == STATE_PLAY_ITEM_SELECT)
  {
    renderPlayItemSelectPage();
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
  else if (currentState == STATE_VISIT)
  {
    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(35, 20);
    canvas.print("BLE PLAY!");

    if (friendFound && (millis() - lastFriendSeen < 6000))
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
      canvas.setCursor(42, 130);
      canvas.print("Scanning nearby BLE pet...");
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
// 8. 觸控手勢與各頁面操作
// ==========================================
void handleSettingsTouch(uint16_t tx, uint16_t ty, bool isNewPress)
{
  if (!isNewPress)
    return;

  if (ty >= 188 && ty <= 222 && tx >= 16 && tx <= 224)
  {
    if (!confirmResetPet)
    {
      confirmResetPet = true;
    }
    else
    {
      resetPetData();
    }
    return;
  }

  confirmResetPet = false;

  if (ty >= 138 && ty <= 176 && tx >= 16 && tx <= 224)
  {
    updateBLEAdvertisingPayload();
    if (pAdvertising != nullptr)
    {
      pAdvertising->start();
    }
    bleStatusMsg = bleConnected ? "CONNECTED" : "ADVERTISING";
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
            myPet.stage = 0;
            elapsedStageMs = 0;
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
          markMainScreenDirty();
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
            if (countBagItems() > 0)
            {
              currentState = STATE_PLAY_ITEM_SELECT;
            }
            else
            {
              startPlayOrWorkout(0);
            }
          }
          else if (ty > 132 && ty < 168)
          {
            lastBoughtSlotIdx = -1;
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
        bool isHuman = (myPet.type == 2);
        int foodIds[2] = {isHuman ? 2 : 0, isHuman ? 3 : 1};

        if (tx > 18 && tx < 222)
        {
          int shown = 0;
          for (int i = 0; i < 2; i++)
          {
            int fid = foodIds[i];
            if (myPet.foodQty[fid] <= 0)
              continue;
            int by = 56 + shown * 68;
            if (ty > by && ty < by + 48)
            {
              myPet.foodQty[fid]--;
              selectedFoodType = fid;
              myPet.hunger = min(100, myPet.hunger + getFoodHungerGain(fid));
              myPet.happiness = min(100, myPet.happiness + getFoodHappyGain(fid));
              currentAction = "EAT";
              actionEndTime = millis() + 3000;
              lastAnimTime = millis();
              animFrame = 0;
              savePet();
              markMainScreenDirty();
              currentState = STATE_MAIN;
              return;
            }
            shown++;
          }
        }
        if (ty > 210 && ty < 258)
        {
          currentState = STATE_ACTIONS;
        }
      }
      else if (currentState == STATE_ITEM_SELECT)
      {
        ShopCardEntry entries[4];
        buildShopEntries(entries);

        for (int i = 0; i < 4; i++)
        {
          int col = i % 2;
          int row = i / 2;
          int x0 = SHOP_COL_X[col];
          int y0 = SHOP_ROW_Y[row];
          if ((int)tx >= x0 && (int)tx <= x0 + SHOP_CARD_W &&
              (int)ty >= y0 && (int)ty <= y0 + SHOP_CARD_H)
          {
            if (entries[i].kind == 1)
            {
              if (!entries[i].owned && myPet.coins >= entries[i].price && addItemToBag(entries[i].id))
              {
                myPet.coins -= entries[i].price;
                lastBoughtSlotIdx = i;
                lastBoughtAnimMs = millis();
                lastAnimTime = millis();
                animFrame = 0;
                savePet();
              }
            }
            else
            {
              if (myPet.coins >= entries[i].price && myPet.foodQty[entries[i].id] < 99)
              {
                myPet.coins -= entries[i].price;
                myPet.foodQty[entries[i].id]++;
                lastBoughtSlotIdx = i;
                lastBoughtAnimMs = millis();
                lastAnimTime = millis();
                animFrame = 0;
                savePet();
              }
            }
            return;
          }
        }

        if (ty >= 220 && ty <= 268)
        {
          lastBoughtSlotIdx = -1;
          currentState = STATE_ACTIONS;
        }
      }
      else if (currentState == STATE_PLAY_ITEM_SELECT)
      {
        if (tx > 18 && tx < 222)
        {
          int row = 0;
          for (int i = 0; i < MAX_BAG_ITEMS; i++)
          {
            int id = myPet.bagItems[i];
            if (id <= 0)
              continue;
            int by = 44 + row * 38;
            if (ty > by && ty < by + 32)
            {
              startPlayOrWorkout(id);
              return;
            }
            row++;
          }
          if (ty > 176 && ty < 212)
          {
            startPlayOrWorkout(0);
            return;
          }
        }
        if (ty > 214 && ty < 260)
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

      if (!swipeHandled && abs(dx) > 45 && abs(dx) > abs(dy) * 1.2)
      {
        if (dx > 0)
        {
          if (currentState == STATE_MAIN)
          {
            currentState = STATE_LV_UI;
            if (ui_WatchScreen != nullptr)
            {
              lv_scr_load(ui_WatchScreen);
              lv_obj_invalidate(ui_WatchScreen);
            }
            swipeHandled = true;
            petDistance = 0;
          }
          else if (currentState == STATE_ACTIONS)
          {
            markMainScreenDirty();
            currentState = STATE_MAIN;
            swipeHandled = true;
          }
          else if (currentState == STATE_SETTINGS)
          {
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
            markMainScreenDirty();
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
  initBLE();
  unsigned long t0 = millis();
  lastActivityTime = t0;
  lastStageCheckTime = t0;
  lastHungerDecayTime = t0;
  lastHappyDecayTime = t0;
}

void loop()
{
  unsigned long now = millis();

  handleTouch();

  if (lastStageCheckTime == 0)
    lastStageCheckTime = now;
  unsigned long dtStage = now - lastStageCheckTime;
  lastStageCheckTime = now;

  if (!isSleeping && myPet.initialized && myPet.stage < MAX_STAGE)
  {
    elapsedStageMs += dtStage;
    if (elapsedStageMs >= EVOLVE_INTERVAL_MS)
    {
      elapsedStageMs -= EVOLVE_INTERVAL_MS;
      myPet.stage++;
      savePet();
    }
  }

  if (!isSleeping && myPet.initialized)
  {
    unsigned long hInterval = getHungerDecayIntervalMs(myPet.type, myPet.stage);
    unsigned long cInterval = getHappyDecayIntervalMs(myPet.type, myPet.stage);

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
  }

  if (now - lastBleAdvUpdate > 5000)
  {
    lastBleAdvUpdate = now;
    updateBLEAdvertisingPayload();
  }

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
    if (ui_WatchScreen != nullptr && lv_scr_act() != ui_WatchScreen)
    {
      lv_scr_load(ui_WatchScreen);
    }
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
      scanNearbyBLEFriends();
      if (friendFound && (now - lastFriendSeen < 4000))
      {
        myPet.happiness = min(100, myPet.happiness + 1);
      }
    }
  }

  if (currentAction != "IDLE" && now > actionEndTime)
  {
    currentAction = "IDLE";
    if (activePlayItem > 0)
    {
      activePlayItem = 0;
    }
  }

  renderUI();
  delay(20);
}