#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>

void setupDisplay();
void showMessage(String l1, String l2, String l3, int delayMs);
void displayMedicineInfo();
void displayPatientInfo();

#endif