#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <time.h>

extern "C"
{
#include "lvgl.h"
}

extern LGFX tft;
extern LGFX_Sprite canvas;
extern bool bleTimeSynced;

extern "C"
{
    extern const lv_img_dsc_t BG_MAN_MORNING;
    extern const lv_img_dsc_t BG_MAN_DUSK;
    extern const lv_img_dsc_t BG_MAN_NIGHT;
    extern const lv_img_dsc_t BG_PET_MORNING;
    extern const lv_img_dsc_t BG_PET_DUSK;
    extern const lv_img_dsc_t BG_PET_NIGHT;
}

enum PetDayPeriod
{
    PERIOD_MORNING = 0, // 06:00 - 15:00
    PERIOD_DUSK = 1,    // 15:00 - 18:00
    PERIOD_NIGHT = 2    // 其他時間
};

// 取得目前分鐘數（0..1439）；尚未 BLE 對時時預設 12:00（720）
inline int getCurrentMinutesOfDay()
{
    if (bleTimeSynced)
    {
        time_t tNow = time(nullptr);
        struct tm timeinfo;
        if (localtime_r(&tNow, &timeinfo) != nullptr && timeinfo.tm_year > (2020 - 1900))
        {
            return timeinfo.tm_hour * 60 + timeinfo.tm_min;
        }
    }
    unsigned long sec = millis() / 1000UL;
    int hh = (12 + (int)(sec / 3600UL)) % 24;
    int mm = (int)((sec / 60UL) % 60UL);
    return hh * 60 + mm;
}

inline PetDayPeriod getPetDayPeriod()
{
    int mins = getCurrentMinutesOfDay();
    // 06:00 = 360, 15:00 = 900, 18:00 = 1080
    if (mins >= 360 && mins < 900)
        return PERIOD_MORNING;
    if (mins >= 900 && mins < 1080)
        return PERIOD_DUSK;
    return PERIOD_NIGHT;
}

inline const lv_img_dsc_t *selectBackgroundImg(int petType, PetDayPeriod period)
{
    if (petType == 2)
    {
        if (period == PERIOD_MORNING)
            return &BG_MAN_MORNING;
        if (period == PERIOD_DUSK)
            return &BG_MAN_DUSK;
        return &BG_MAN_NIGHT;
    }
    else
    {
        if (period == PERIOD_MORNING)
            return &BG_PET_MORNING;
        if (period == PERIOD_DUSK)
            return &BG_PET_DUSK;
        return &BG_PET_NIGHT;
    }
}
inline uint16_t rgb332ToRgb565(uint8_t c8)
{
    uint8_t r3 = (c8 >> 5) & 0x07; // 3-bit Red
    uint8_t g3 = (c8 >> 2) & 0x07; // 3-bit Green
    uint8_t b2 = c8 & 0x03;        // 2-bit Blue

    uint16_t r5 = (r3 * 255 + 3) / 7; // 擴展到 5-bit (0..31)
    uint16_t g6 = (g3 * 255 + 3) / 7; // 擴展到 6-bit (0..63)
    uint16_t b5 = (b2 * 255 + 1) / 3; // 擴展到 5-bit (0..31)

    return (uint16_t)((r5 << 11) | (g6 << 5) | b5);
}

inline void drawTrueColorBackground(const lv_img_dsc_t *img, bool swapBytes = false)
{
    if (img == nullptr || img->data == nullptr)
        return;

    int w = img->header.w > 0 ? (int)img->header.w : 240;
    int h = img->header.h > 0 ? (int)img->header.h : 280;
    const uint8_t *p = img->data;
    bool is8Bit = (img->header.cf == LV_IMG_CF_INDEXED_1BIT) ||
                  (img->header.cf == LV_IMG_CF_INDEXED_2BIT) ||
                  (img->header.cf == LV_IMG_CF_INDEXED_4BIT) ||
                  (img->header.cf == LV_IMG_CF_INDEXED_8BIT) ||
                  (img->data_size == (uint32_t)(w * h));

    canvas.startWrite();
    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            size_t pixelIdx = (size_t)y * (size_t)w + (size_t)x;
            uint16_t c = 0;

            if (is8Bit)
            {
                c = rgb332ToRgb565(p[pixelIdx]);
            }
            else
            {
                size_t idx = pixelIdx * 2;
                c = (uint16_t)p[idx] | ((uint16_t)p[idx + 1] << 8);
            }

            if (swapBytes)
            {
                c = (uint16_t)((c >> 8) | (c << 8));
            }
            canvas.writePixel(x, y, c);
        }
    }
    canvas.endWrite();
}
inline void drawMainPetBackground(int petType)
{
    PetDayPeriod period = getPetDayPeriod();
    const lv_img_dsc_t *bgImg = selectBackgroundImg(petType, period);
    // 若顏色紅藍相反，請把 false 改成 true
    drawTrueColorBackground(bgImg, false);
}