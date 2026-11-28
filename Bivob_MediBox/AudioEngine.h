#ifndef AUDIO_ENGINE_H
#define AUDIO_ENGINE_H

#include <Arduino.h>

void setupAudio();
void speak(const String &text);
void serviceAudio();
void announceCurrentMedicine();
String urlEncode(const String &str);

#endif