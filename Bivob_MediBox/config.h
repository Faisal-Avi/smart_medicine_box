#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ================= PIN ASSIGNMENTS =================
#define OLED_SDA          17
#define OLED_SCL          18
#define NAV_BUTTON_PIN    16
#define TAKEN_BUTTON_PIN  5
#define I2S_BCLK          15
#define I2S_LRC           10
#define I2S_DOUT          11
#define STATUS_LED        12

// ================= OLED SETTINGS =================
#define SCREEN_WIDTH      128
#define SCREEN_HEIGHT     64
#define OLED_RESET        -1
#define SCREEN_ADDRESS    0x3C
#define DEBOUNCE_DELAY    250

// ================= API CREDENTIALS & URLS =================
const char* const DEVICE_ID  = "22564";
const char* const DEVICE_KEY = "22564";

const char* const apiGetUrl  = "https://script.google.com/macros/s/AKfycbyMySSMK81yoaSS8OqqtHKb3MCZJqVteM6Lt7tj2F2vmufB3rU0TELZH4Alv1g-n-a3Bw/exec";
const char* const apiPostUrl = "https://script.google.com/macros/s/AKfycbyMySSMK81yoaSS8OqqtHKb3MCZJqVteM6Lt7tj2F2vmufB3rU0TELZH4Alv1g-n-a3Bw/exec";
const char* const ttsBaseUrl = "https://translate.google.com/translate_tts?ie=UTF-8&tl=en&client=tw-ob&q=";

// ================= NTP & SYSTEM SETTINGS =================
const char* const ntpServer          = "pool.ntp.org";
const long        gmtOffset_sec      = 6 * 3600; // GMT+6 Bangladesh
const int         daylightOffset_sec = 0;

#define TTS_MAX_BYTES   (512 * 1024)
#define FETCH_INTERVAL  60000

#endif