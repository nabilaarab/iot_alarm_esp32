#include <Arduino.h>

#include <Adafruit_NeoPixel.h>
#include <stdlib.h>
#ifdef __AVR__
#include <avr/power.h> // Required for 16 MHz Adafruit Trinket
#endif


#include <iostream>
#include <string>
using namespace std;
#include "AlarmInfo.h"
#include "WifiUtil.h"
#include "SDUtil.h"

#define NUMPIXELS 10


AlarmInfo::AlarmInfo() {
  audio_id = 0;
  hour = 0;
  minute = 0;
  res_user_answered = false;
  is_esp_alarm = false;
  isActive = false;
  adaptativeBrightness = false;
  typeLedAnimation = 0;
  firebaseUpdated = true;
  alarmRinging = false;
  for(int i = 0 ; i < 7 ; i++)
  {
    daysOfWeek[i] = false;
  }

  // Initialisez également les autres membres de votre tableau colorRGB ici
  for (uint8_t i = 0; i < 4; ++i) {
    for (uint8_t j = 0; j < 3; ++j) {
      colorRGB[i][j] = 0;
    }
  }

  fileName = ""; // Initialisez la chaîne de caractères à une valeur par défaut
  userKey = "";
  espid = "";
}

bool AlarmInfo::isTimeToRing()
{
  uint16_t timeCurrent = WifiUtil::getDayWeekHourMinute();
  for(int i = 0 ; i < 7 ; i++)
  {
    if( (timeCurrent == i * 10000 + hour * 100 + minute) && (isActive) && (daysOfWeek[i]) && (espid.equals(SDUtil::esp_id)) && is_esp_alarm )
    {
      return true;
    }
  }
  
  return false;
}

AlarmInfo AlarmInfo::clone()
{
  AlarmInfo newAlarm;
  newAlarm.audio_id = audio_id;
  newAlarm.hour = hour;
  newAlarm.minute = minute;
  newAlarm.res_user_answered = res_user_answered;
  newAlarm.isActive = isActive;
  newAlarm.adaptativeBrightness = adaptativeBrightness;
  newAlarm.typeLedAnimation = typeLedAnimation;
  newAlarm.firebaseUpdated = firebaseUpdated;
  newAlarm.alarmRinging = alarmRinging;
  newAlarm.is_esp_alarm = is_esp_alarm;
  for(int i = 0 ; i < 7 ; i++)
  {
    daysOfWeek[i] = daysOfWeek[i];
  }
  for (uint8_t i = 0; i < 4; ++i) {
    for (uint8_t j = 0; j < 3; ++j) {
      newAlarm.colorRGB[i][j] = colorRGB[i][j];
    }
  }

  newAlarm.fileName = fileName.c_str();
  newAlarm.userKey = userKey.c_str();
  newAlarm.espid = espid.c_str();

  return newAlarm;
}

