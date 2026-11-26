#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <time.h>
#include <lvgl.h>

#include "ui/ui.h"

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
      cfg.freq_write = 80000000;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = true;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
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
  STATE_LV_UI,   // 右滑進入：SquareLine LVGL 錶面
  STATE_MAIN,    // 中央主畫面：寵物互動與摸摸
  STATE_ACTIONS, // 左滑進入：FEED / PLAY / VISIT 功能頁
  STATE_VISIT    // 連線串門子畫面
};
ScreenState currentState = STATE_SELECT;

struct PetData
{
  bool initialized = false;
  int type = 0;
  char name[12] = "MOCHI";
  int hunger = 80;
  int happiness = 80;
};

PetData myPet;
PetData friendPet;
bool friendFound = false;
unsigned long lastFriendSeen = 0;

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

// 改名用變數
int editCharIdx = 0;
const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";

// ==========================================
// 3. C++ 函式原型宣告 (PlatformIO 必備)
// ==========================================
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p);
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data);
void initSquareLineUI();
void pumpLVGLTicks();
void updateSquareLineClockUI(int hh, int mm, const char *dateStr, const char *petName, int hunger, int happy);
void savePet();
void loadPet();
void enterSleepMode();
void wakeUpFromSleep();
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len);

void initESPNow();
void broadcastMyPet();
void drawPetCharacter(int cx, int cy, int type, String state, int frame);
void drawProgressBar(int x, int y, int w, int h, int val, uint16_t color, String label);
void drawPageDots(int activeIdx, int yPos);
void renderActionsPage();
void renderUI();
void handleTouch();

// ==========================================
// 4. LVGL 8.x 驅動與 SquareLine 橋接
// ==========================================
static const uint16_t LV_BUF_PIXELS = 240 * 40;
static lv_color_t lv_buf_1[LV_BUF_PIXELS];

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);

  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.writePixels((lgfx::rgb565_t *)&color_p->full, w * h, true);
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

void updateSquareLineClockUI(int hh, int mm, const char *dateStr, const char *petName, int hunger, int happy)
{
  pumpLVGLTicks();

  char timeBuf[8];
  snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", hh, mm);
  (void)timeBuf;
  (void)dateStr;
  (void)petName;
  (void)hunger;
  (void)happy;

  // 若你的 SquareLine 專案有建立對應的 Label 元件，可打開以下註解：
  // if (ui_LblTime != nullptr) lv_label_set_text(ui_LblTime, timeBuf);
  // if (ui_LblDate != nullptr) lv_label_set_text(ui_LblDate, dateStr);
}

// ==========================================
// 5. 存檔、休眠與 ESP-NOW
// ==========================================
void savePet()
{
  prefs.begin("tamagotchi", false);
  prefs.putBool("init", true);
  prefs.putInt("type", myPet.type);
  prefs.putString("name", myPet.name);
  prefs.putInt("hunger", myPet.hunger);
  prefs.putInt("happy", myPet.happiness);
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
    currentState = STATE_MAIN;
  }
  prefs.end();
}

void enterSleepMode()
{
  if (isSleeping)
    return;
  savePet();
  isSleeping = true;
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
  WiFi.disconnect();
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
// 6. 繪製共用元件與 LGFX 頁面
// ==========================================
void drawPetCharacter(int cx, int cy, int type, String state, int frame)
{
  int bounce = (frame % 2 == 0) ? 0 : -5;
  if (state == "PLAY")
    bounce = (frame % 2 == 0) ? -12 : 4;
  cy += bounce;

  uint16_t mainColor = TFT_WHITE;
  uint16_t earColor = TFT_PINK;
  if (type == 1)
  {
    mainColor = tft.color565(222, 184, 135);
    earColor = tft.color565(139, 69, 19);
  }
  if (type == 2)
  {
    mainColor = tft.color565(255, 228, 225);
    earColor = TFT_PINK;
  }

  canvas.fillRoundRect(cx - 35, cy - 30, 70, 65, 25, mainColor);

  if (type == 0)
  {
    canvas.fillTriangle(cx - 32, cy - 20, cx - 15, cy - 48, cx - 5, cy - 25, mainColor);
    canvas.fillTriangle(cx + 32, cy - 20, cx + 15, cy - 48, cx + 5, cy - 25, mainColor);
  }
  else if (type == 1)
  {
    canvas.fillRoundRect(cx - 42, cy - 20, 14, 35, 6, earColor);
    canvas.fillRoundRect(cx + 28, cy - 20, 14, 35, 6, earColor);
  }
  else if (type == 2)
  {
    canvas.fillRoundRect(cx - 24, cy - 62, 14, 38, 7, mainColor);
    canvas.fillRoundRect(cx + 10, cy - 62, 14, 38, 7, mainColor);
    canvas.fillRoundRect(cx - 20, cy - 58, 6, 30, 3, earColor);
    canvas.fillRoundRect(cx + 14, cy - 58, 6, 30, 3, earColor);
  }

  if (state == "PET" || state == "PLAY")
  {
    canvas.drawLine(cx - 18, cy - 5, cx - 12, cy - 12, TFT_BLACK);
    canvas.drawLine(cx - 12, cy - 12, cx - 6, cy - 5, TFT_BLACK);
    canvas.drawLine(cx + 6, cy - 5, cx + 12, cy - 12, TFT_BLACK);
    canvas.drawLine(cx + 12, cy - 12, cx + 18, cy - 5, TFT_BLACK);
  }
  else
  {
    canvas.fillCircle(cx - 13, cy - 8, 4, TFT_BLACK);
    canvas.fillCircle(cx + 13, cy - 8, 4, TFT_BLACK);
  }

  canvas.fillCircle(cx - 22, cy + 2, 5, TFT_PINK);
  canvas.fillCircle(cx + 22, cy + 2, 5, TFT_PINK);

  if (state == "EAT")
  {
    canvas.fillCircle(cx, cy + 8, (frame % 2 == 0) ? 7 : 3, TFT_RED);
    canvas.fillTriangle(cx + 35, cy + 15, cx + 48, cy - 5, cx + 60, cy + 15, TFT_WHITE);
    canvas.fillRect(cx + 43, cy + 8, 10, 7, TFT_BLACK);
  }
  else
  {
    canvas.drawArc(cx, cy + 4, 6, 5, 20, 160, TFT_BLACK);
  }

  if (state == "PET")
  {
    canvas.fillCircle(cx - 35, cy - 40 - (frame * 4), 5, TFT_RED);
    canvas.fillCircle(cx + 38, cy - 35 - (frame * 4), 5, TFT_RED);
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
  canvas.setCursor(56, 20);
  canvas.print("ACTIONS");

  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.setTextSize(1);
  canvas.setCursor(48, 46);
  canvas.printf("%s  |  HUNGER:%d%%  HEART:%d%%", myPet.name, myPet.hunger, myPet.happiness);

  canvas.fillRoundRect(25, 66, 190, 48, 12, tft.color565(210, 110, 40));
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(2);
  canvas.setCursor(92, 82);
  canvas.print("FEED");

  canvas.fillRoundRect(25, 124, 190, 48, 12, tft.color565(60, 150, 90));
  canvas.setCursor(92, 140);
  canvas.print("PLAY");

  canvas.fillRoundRect(25, 182, 190, 48, 12, tft.color565(60, 110, 200));
  canvas.setCursor(86, 198);
  canvas.print("VISIT");

  drawPageDots(2, 252);
}

void renderUI()
{
  if (currentState == STATE_ACTIONS)
  {
    renderActionsPage();
    canvas.pushSprite(0, 0);
    return;
  }

  canvas.fillScreen(tft.color565(30, 34, 45));

  if (currentState == STATE_SELECT)
  {
    canvas.setTextColor(TFT_YELLOW);
    canvas.setTextSize(2);
    canvas.setCursor(38, 25);
    canvas.print("CHOOSE PET!");

    const char *types[3] = {"CAT", "DOG", "RABBIT"};
    for (int i = 0; i < 3; i++)
    {
      int bx = 25, by = 70 + i * 62;
      canvas.fillRoundRect(bx, by, 190, 50, 12, tft.color565(60, 70, 95));
      canvas.drawRoundRect(bx, by, 190, 50, 12, TFT_WHITE);
      canvas.setTextColor(TFT_WHITE);
      canvas.setCursor(bx + 65, by + 17);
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
      uint16_t boxCol = (i == editCharIdx) ? TFT_YELLOW : TFT_DARKGREY;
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

    drawPetCharacter(120, 148, myPet.type, currentAction, animFrame);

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
// 7. 觸控手勢與主迴圈邏輯
// ==========================================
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
          if (ty > 70 + i * 62 && ty < 120 + i * 62)
          {
            myPet.type = i;
            memset(myPet.name, 0, sizeof(myPet.name));
            strcpy(myPet.name, "MOCHI ");
            editCharIdx = 0;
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
            char c = myPet.name[editCharIdx];
            const char *pos = strchr(charset, c);
            int nextIdx = (pos == NULL) ? 0 : ((pos - charset + 1) % strlen(charset));
            myPet.name[editCharIdx] = charset[nextIdx];
          }
          else
          {
            editCharIdx = (editCharIdx + 1) % 6;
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
          editCharIdx = 0;
          currentState = STATE_RENAME;
        }
      }
      else if (currentState == STATE_ACTIONS)
      {
        if (tx > 25 && tx < 215)
        {
          if (ty > 66 && ty < 114)
          {
            myPet.hunger = min(100, myPet.hunger + 20);
            currentAction = "EAT";
            actionEndTime = millis() + 2000;
            savePet();
            currentState = STATE_MAIN;
          }
          else if (ty > 124 && ty < 172)
          {
            myPet.happiness = min(100, myPet.happiness + 15);
            myPet.hunger = max(0, myPet.hunger - 5);
            currentAction = "PLAY";
            actionEndTime = millis() + 2000;
            savePet();
            currentState = STATE_MAIN;
          }
          else if (ty > 182 && ty < 230)
          {
            currentState = STATE_VISIT;
            friendFound = false;
          }
        }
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
          // 向右滑：主畫面 -> LVGL 錶面；功能頁 -> 回到主畫面
          if (currentState == STATE_MAIN)
          {
            currentState = STATE_LV_UI;
            lv_obj_invalidate(lv_scr_act()); // 強制重繪 LVGL 畫面覆蓋原本的 LGFX 畫面
            swipeHandled = true;
            petDistance = 0;
          }
          else if (currentState == STATE_ACTIONS)
          {
            currentState = STATE_MAIN;
            swipeHandled = true;
          }
        }
        else if (dx < 0)
        {
          // 向左滑：主畫面 -> 功能頁；LVGL 錶面 -> 回到主畫面
          if (currentState == STATE_MAIN)
          {
            currentState = STATE_ACTIONS;
            swipeHandled = true;
            petDistance = 0;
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
  initESPNow();
  lastActivityTime = millis();
}

void loop()
{
  unsigned long now = millis();

  handleTouch();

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
    struct tm timeinfo;
    int hh = 12, mm = 0;
    char dateBuf[24] = "THU  11/26";
    if (getLocalTime(&timeinfo, 5))
    {
      hh = timeinfo.tm_hour;
      mm = timeinfo.tm_min;
      strftime(dateBuf, sizeof(dateBuf), "%a  %m/%d", &timeinfo);
    }
    else
    {
      unsigned long totalSec = millis() / 1000;
      hh = (12 + (totalSec / 3600)) % 24;
      mm = (totalSec / 60) % 60;
    }

    updateSquareLineClockUI(hh, mm, dateBuf, myPet.name, myPet.hunger, myPet.happiness);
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
    if (currentState == STATE_MAIN || currentState == STATE_LV_UI || currentState == STATE_ACTIONS)
    {
      myPet.hunger = max(0, myPet.hunger - 1);
      myPet.happiness = max(0, myPet.happiness - 1);
      savePet();
    }
  }

  renderUI();
  delay(20);
}