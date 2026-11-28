#ifndef NETWORK_API_H
#define NETWORK_API_H

#include <Arduino.h>

bool fetchDataFromAPI();
void parseJSONData(String &jsonString);
void recordMedicineTaken();

#endif