#include "DisplayManager.h"
#include "Config.h"
#include "DataTypes.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

TwoWire I2C_OLED = TwoWire(0);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &I2C_OLED, OLED_RESET);

void setupDisplay() {
  I2C_OLED.begin(OLED_SDA, OLED_SCL, 400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;);
  }
  display.clearDisplay();
  display.display();
}

void showMessage(String l1, String l2, String l3, int delayMs) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10); display.println(l1);
  display.setCursor(0, 25); display.println(l2);
  display.setCursor(0, 40); display.println(l3);
  display.display();
  delay(delayMs);
}

void displayMedicineInfo() {
  if (!dataLoaded || patientCount == 0) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Patient: ");
  display.println(patients[currentPatientIndex].patient_name);
  display.drawLine(0, 10, SCREEN_WIDTH, 10, SSD1306_WHITE);

  Medicine &med = patients[currentPatientIndex].medicines[currentMedicineIndex];
  display.setCursor(0, 14);
  display.print(med.medicine_name);
  if (med.isTaken) display.print(" [TAKEN]");

  display.setCursor(0, 26);
  display.print("Dose: ");
  display.print(med.dosage);
  display.print(" (");
  display.print(med.duration);
  display.println(")");

  if (med.meal_type.length() > 0 && med.meal_type != "null") {
    display.setCursor(0, 38);
    if      (med.meal_type.indexOf("After")  >= 0) display.print("After Meal");
    else if (med.meal_type.indexOf("Before") >= 0) display.print("Before Meal");
    else display.print(med.meal_type);
  }

  display.setCursor(0, 51);
  display.print("Time: ");
  display.print(med.alarm_time);

  char progress[10];
  sprintf(progress, "%d/%d", currentMedicineIndex + 1, patients[currentPatientIndex].medicineCount);
  display.setCursor(SCREEN_WIDTH - 28, SCREEN_HEIGHT - 8);
  display.print(progress);
  display.display();
}

void displayPatientInfo() {
  if (!dataLoaded || patientCount == 0) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,  0); display.println("=== PATIENT INFO ===");
  display.setCursor(0, 14); display.print("Name: "); display.println(patients[currentPatientIndex].patient_name);
  display.setCursor(0, 26); display.print("Age : "); display.print(String(patients[currentPatientIndex].age));
  display.print("  ");      display.println(patients[currentPatientIndex].gender);
  display.setCursor(0, 40); display.print("Active Meds: ");
  display.println(String(patients[currentPatientIndex].medicineCount));
  display.setCursor(0, 53); display.print(">> Press button >>");
  display.display();
}