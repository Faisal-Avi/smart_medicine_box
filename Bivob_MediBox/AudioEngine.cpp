#include "AudioEngine.h"
#include "Config.h"
#include "DataTypes.h"
#include <WiFi.h>               // এই লাইনটি যোগ করা হয়েছে
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <AudioFileSourcePROGMEM.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>

AudioGeneratorMP3      *mp3  = nullptr;
AudioFileSourcePROGMEM *file = nullptr;
AudioOutputI2S         *out  = nullptr;

uint8_t *ttsBuffer = nullptr;
size_t   ttsSize   = 0;

void setupAudio() {
  ttsBuffer = (uint8_t *)ps_malloc(TTS_MAX_BYTES);
  if (!ttsBuffer) {
    Serial.println("WARNING: PSRAM alloc failed, TTS disabled");
  }
  out = new AudioOutputI2S(0, AudioOutputI2S::EXTERNAL_I2S);
  out->SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  out->SetOutputModeMono(true);
  out->SetGain(0.9);
  audioReady = true;
}

String urlEncode(const String &str) {
  String encoded = "";
  char buf[4];
  for (unsigned int i = 0; i < str.length(); i++) {
    char c = str.charAt(i);
    if (isalnum(c))    encoded += c;
    else if (c == ' ') encoded += "%20";
    else { sprintf(buf, "%%%02X", (unsigned char)c); encoded += buf; }
  }
  return encoded;
}

bool downloadTTS(const String &text) {
  if (!ttsBuffer) return false;
  String url = String(ttsBaseUrl) + urlEncode(text);

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15000);
  HTTPClient http;
  http.begin(client, url);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  http.addHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64)");

  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    http.end();
    return false;
  }

  int contentLen = http.getSize();
  NetworkClient *stream = http.getStreamPtr(); // ESP32 Core 3.x নিরাপদ টাইপ
  ttsSize = 0;
  unsigned long lastRead = millis();

  while (http.connected() && (millis() - lastRead) < 5000) {
    size_t avail = stream->available();
    if (avail) {
      if (ttsSize + avail > TTS_MAX_BYTES) avail = TTS_MAX_BYTES - ttsSize;
      int got = stream->readBytes(ttsBuffer + ttsSize, avail);
      ttsSize += got;
      lastRead = millis();
      if (ttsSize >= TTS_MAX_BYTES) break;
      if (contentLen > 0 && (int)ttsSize >= contentLen) break;
    } else {
      delay(5);
    }
  }

  http.end();
  return ttsSize > 0;
}

void speak(const String &text) {
  if (!audioReady) return;
  if (mp3 && mp3->isRunning()) mp3->stop();
  if (file) { delete file; file = nullptr; }
  if (mp3)  { delete mp3;  mp3  = nullptr; }
  if (!downloadTTS(text)) return;
  file = new AudioFileSourcePROGMEM(ttsBuffer, ttsSize);
  mp3  = new AudioGeneratorMP3();
  audioPlaying = mp3->begin(file, out);
}

void serviceAudio() {
  if (mp3 && mp3->isRunning()) {
    if (!mp3->loop()) {
      mp3->stop();
      audioPlaying = false;
    }
  } else {
    audioPlaying = false;
  }
}

void announceCurrentMedicine() {
  if (!dataLoaded || patientCount == 0 || !audioReady) return;
  Patient  &pt  = patients[currentPatientIndex];
  Medicine &med = pt.medicines[currentMedicineIndex];
  String sentence = pt.patient_name + ", take " + med.medicine_name + ", dosage " + med.dosage;
  if (med.meal_type.length() > 0 && med.meal_type != "null") {
    if      (med.meal_type.indexOf("After")  >= 0) sentence += ", After Meal";
    else if (med.meal_type.indexOf("Before") >= 0) sentence += ", Before Meal";
    else sentence += ", " + med.meal_type;
  }
  Serial.println("Speaking: " + sentence);
  speak(sentence);
}