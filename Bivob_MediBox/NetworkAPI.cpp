#include "NetworkAPI.h"
#include "Config.h"
#include "DataTypes.h"
#include "DisplayManager.h"
#include "AudioEngine.h"
#include "AlarmLogic.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

void parseJSONData(String &jsonString) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, jsonString);
  if (error || !doc.containsKey("data")) {
    dataLoaded = false;
    return;
  }

  JsonArray dataArray = doc["data"];
  if (dataArray.size() == 0) {
    patientCount = 0;
    dataLoaded   = false;
    return;
  }

  // ১. পুরনো isTaken স্ট্যাটাস সাময়িক ব্যাকআপ রাখা
  struct TakenKey { String pName; String mName; String aTime; bool isTaken; };
  TakenKey takenBackup[100];
  int takenCount = 0;
  for (int i = 0; i < patientCount && takenCount < 100; i++) {
    for (int j = 0; j < patients[i].medicineCount && takenCount < 100; j++) {
      if (patients[i].medicines[j].isTaken) {
        takenBackup[takenCount++] = {
          patients[i].patient_name,
          patients[i].medicines[j].medicine_name,
          patients[i].medicines[j].alarm_time,
          true
        };
      }
    }
  }

  // ২. নিরাপদ উপায়ে স্লট রিসেট
  for (int i = 0; i < 10; i++) {
    patients[i].medicineCount = 0;
  }
  patientCount = 0;

  String today = getTodayDate();

  // ৩. নতুন শিডিউল ডাটা প্রসেস
  for (JsonObject item : dataArray) {
    String endDate = item["end_date"] | "Ongoing";
    if (endDate != "Ongoing" && today.length() > 0 && endDate.length() > 0) {
      if (today > endDate) continue;
    }

    String pName   = item["patient_name"] | "Unknown";
    int    pAge    = item["patient_age"]   | 0;
    String pGender = item["gender"]         | "";
    String mName   = item["medicine_name"] | "Unknown";
    String aTime   = item["alarm_time"]    | "";

    int pIndex = -1;
    for (int i = 0; i < patientCount; i++) {
      if (patients[i].patient_name == pName) { pIndex = i; break; }
    }
    if (pIndex == -1) {
      if (patientCount >= 10) continue;
      pIndex = patientCount;
      patients[pIndex].patient_name  = pName;
      patients[pIndex].age           = pAge;
      patients[pIndex].gender        = pGender;
      patients[pIndex].medicineCount = 0;
      patientCount++;
    }

    if (patients[pIndex].medicineCount >= 20) continue;
    int mCount = patients[pIndex].medicineCount;
    patients[pIndex].medicines[mCount].medicine_name  = mName;
    patients[pIndex].medicines[mCount].dosage         = item["dosage_amount"] | "";
    patients[pIndex].medicines[mCount].meal_type      = item["meal_timing"]   | "";
    patients[pIndex].medicines[mCount].alarm_time     = aTime;
    patients[pIndex].medicines[mCount].duration       = item["duration"]      | "Ongoing";
    patients[pIndex].medicines[mCount].end_date       = endDate;
    patients[pIndex].medicines[mCount].triggeredToday = false;
    patients[pIndex].medicines[mCount].isTaken        = false;

    // ৪. ব্যাকআপ থেকে স্ট্যাটাস রিস্টোর
    for (int b = 0; b < takenCount; b++) {
      if (takenBackup[b].pName == pName &&
          takenBackup[b].mName == mName &&
          takenBackup[b].aTime == aTime) {
        patients[pIndex].medicines[mCount].isTaken = true;
        break;
      }
    }

    patients[pIndex].medicineCount++;
  }

  dataLoaded = (patientCount > 0);
}

bool fetchDataFromAPI() {
  if (WiFi.status() != WL_CONNECTED) return false;

  String getUrl = String(apiGetUrl) + "?deviceId=" + String(DEVICE_ID) + "&key=" + String(DEVICE_KEY);

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(20000);

  HTTPClient http;
  http.begin(client, getUrl);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(20000);

  int httpCode = http.GET();
  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    http.end();
    if (payload.length() > 0) {
      parseJSONData(payload);

      if (patientCount == 0) {
        currentPatientIndex  = 0;
        currentMedicineIndex = 0;
      } else {
        if (currentPatientIndex >= patientCount) {
          currentPatientIndex  = 0;
          currentMedicineIndex = 0;
        } else if (currentMedicineIndex >= patients[currentPatientIndex].medicineCount) {
          currentMedicineIndex = 0;
        }
      }
      return dataLoaded;
    }
  }
  http.end();
  return false;
}

void recordMedicineTaken() {
  if (!dataLoaded || patientCount == 0) return;

  Patient  &pt  = patients[currentPatientIndex];
  Medicine &med = pt.medicines[currentMedicineIndex];

  if (!isTimeWindowValid(med.alarm_time)) {
    showMessage("NOT TIME YET!", med.medicine_name, "Alarm: " + med.alarm_time, 1500);
    displayMedicineInfo();
    speak("It is not time for this medicine yet. Please check the alarm time.");
    return;
  }

  if (med.isTaken) {
    showMessage("ALREADY TAKEN!", med.medicine_name, "Recorded earlier", 1500);
    displayMedicineInfo();
    speak("You have already taken this medicine dose.");
    return;
  }

  showMessage("Recorded!", "Updating Cloud...", pt.patient_name, 200);

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(8000);

  HTTPClient http;
  if (http.begin(client, String(apiPostUrl))) {
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String postData =
      "deviceId="     + urlEncode(String(DEVICE_ID))        +
      "&key="         + urlEncode(String(DEVICE_KEY))       +
      "&patientName=" + urlEncode(pt.patient_name)          +
      "&medicineName="+ urlEncode(med.medicine_name)        +
      "&dosage="      + urlEncode(med.dosage)               +
      "&status=Taken";

    int httpResponseCode = http.POST(postData);
    Serial.printf("Log POST response: %d\n", httpResponseCode);

    if (httpResponseCode > 0) {
      String resp = http.getString();
      Serial.println("Cloud Response: " + resp);
      med.isTaken = true;
    } else {
      Serial.printf("POST failed: %s\n", http.errorToString(httpResponseCode).c_str());
    }
    http.end();
  }

  displayMedicineInfo();
  delay(80);
  speak("Thank you, medicine status recorded.");
}