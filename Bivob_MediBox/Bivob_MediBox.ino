/*
 * ===============================================================
 * Bivob Smart Medicine Box v7 — Modular Firmware (ESP32-S3)
 * ===============================================================
 * Board Settings in Arduino IDE:
 *   - Board: "ESP32S3 Dev Module"
 *   - PSRAM: "OPI PSRAM"
 *   - Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"
 * ===============================================================
 */

#include <WiFiManager.h>
#include "time.h"
#include "Config.h"
#include "DataTypes.h"
#include "DisplayManager.h"
#include "AudioEngine.h"
#include "NetworkAPI.h"
#include "AlarmLogic.h"

// Global Definitions
Patient patients[10];
int patientCount          = 0;
int currentPatientIndex   = 0;
int currentMedicineIndex  = 0;

bool dataLoaded   = false;
bool audioReady   = false;
bool audioPlaying = false;

unsigned long lastNavPress   = 0;
unsigned long lastTakenPress = 0;
unsigned long lastFetchTime  = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);

  setupDisplay();
  setupButtons();
  showMessage("Starting...", "Bivob MediBox", "", 1000);
  showMessage("WiFi Setup", "Connect to AP:", "Bivob Medicine Box", 1500);

  WiFiManager wm;
  wm.setDebugOutput(false);
  wm.setConnectTimeout(20);
  bool connected = wm.autoConnect("Bivob Medicine Box", "12345678");
  if (!connected) {
    showMessage("WiFi Failed!", "Restarting...", "", 3000);
    ESP.restart();
  }

  digitalWrite(STATUS_LED, HIGH);
  showMessage("WiFi Connected!", WiFi.localIP().toString(), "Syncing Time...", 1500);
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  setupAudio();

  bool ok = false;
  for (int attempt = 1; attempt <= 3 && !ok; attempt++) {
    Serial.printf("\n=== Fetch attempt %d/3 ===\n", attempt);
    ok = fetchDataFromAPI();
    if (!ok) {
      showMessage("Retry " + String(attempt) + "/3", "Connecting...", "", 1500);
      delay(1500);
    }
  }

  if (dataLoaded && patientCount > 0) {
    showMessage("Data Loaded!", String(patientCount) + " Patient(s)", "", 1200);
    displayPatientInfo();
    delay(1500);
    displayMedicineInfo();
    announceCurrentMedicine();
  } else {
    showMessage("No Active Meds!", "Prescription Clean", "Ready...", 3000);
  }
}

void loop() {
  serviceAudio();

  if (dataLoaded && patientCount > 0 && !audioPlaying) {
    if (digitalRead(NAV_BUTTON_PIN) == LOW && (millis() - lastNavPress) > DEBOUNCE_DELAY) {
      lastNavPress = millis();
      nextMedicine();
      announceCurrentMedicine();
    }
    if (digitalRead(TAKEN_BUTTON_PIN) == LOW && (millis() - lastTakenPress) > 600) {
      lastTakenPress = millis();
      recordMedicineTaken();
    }
  }

  checkAlarms();

  if (millis() - lastFetchTime > FETCH_INTERVAL) {
    lastFetchTime = millis();
    fetchDataFromAPI();
  }

  delay(2);
}