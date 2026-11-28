#include "AlarmLogic.h"
#include "Config.h"
#include "DataTypes.h"
#include "DisplayManager.h"
#include "AudioEngine.h"
#include "time.h"

void setupButtons() {
  pinMode(NAV_BUTTON_PIN,   INPUT_PULLUP);
  pinMode(TAKEN_BUTTON_PIN, INPUT_PULLUP);
}

String getTodayDate() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "";
  char dateStr[12];
  strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", &timeinfo);
  return String(dateStr);
}

int timeToMinutes(String t) {
  int colon = t.indexOf(':');
  if (colon == -1) return -1;
  return (t.substring(0, colon).toInt() * 60) + t.substring(colon + 1).toInt();
}

bool isTimeWindowValid(String alarmTime) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return true;
  int currentMin = (timeinfo.tm_hour * 60) + timeinfo.tm_min;
  int alarmMin   = timeToMinutes(alarmTime);
  if (alarmMin == -1) return true;
  int diff = currentMin - alarmMin;
  return (diff >= -15 && diff <= 45);
}

void nextMedicine() {
  currentMedicineIndex++;
  if (currentMedicineIndex >= patients[currentPatientIndex].medicineCount) {
    currentMedicineIndex = 0;
    currentPatientIndex++;
    if (currentPatientIndex >= patientCount) currentPatientIndex = 0;
    displayPatientInfo();
    delay(1200);
  }
  displayMedicineInfo();
}

void checkAlarms() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;
  char currentTime[6];
  strftime(currentTime, sizeof(currentTime), "%H:%M", &timeinfo);
  String nowTime = String(currentTime);

  for (int i = 0; i < patientCount; i++) {
    for (int j = 0; j < patients[i].medicineCount; j++) {
      if (patients[i].medicines[j].alarm_time == nowTime && !patients[i].medicines[j].triggeredToday) {
        currentPatientIndex  = i;
        currentMedicineIndex = j;
        patients[i].medicines[j].isTaken = false;
        displayMedicineInfo();
        announceCurrentMedicine();
        patients[i].medicines[j].triggeredToday = true;
      }
      if (nowTime == "00:00") {
        patients[i].medicines[j].triggeredToday = false;
        patients[i].medicines[j].isTaken        = false;
      }
    }
  }
}