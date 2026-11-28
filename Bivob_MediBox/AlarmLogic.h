#ifndef ALARM_LOGIC_H
#define ALARM_LOGIC_H

#include <Arduino.h>

void setupButtons();
void nextMedicine();
void checkAlarms();
String getTodayDate();
int timeToMinutes(String t);
bool isTimeWindowValid(String alarmTime);

#endif