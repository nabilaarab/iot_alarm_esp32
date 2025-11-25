#ifndef ALARM_INFO_H
#define ALARM_INFO_H
#include <Arduino.h>
#include <stdlib.h>
#ifdef __AVR__
#include <avr/power.h> // Required for 16 MHz Adafruit Trinket
#endif
#include <iostream>
#include <string>
using namespace std;

class AlarmInfo
{
public:
  // Constructeurs
  AlarmInfo();

  // variables
  uint16_t audio_id;
  uint16_t typeLedAnimation;
  bool daysOfWeek[7];
  uint8_t hour;
  uint8_t minute;
  bool res_user_answered;
  bool adaptativeBrightness;
  bool isActive;
  bool is_esp_alarm;
  bool firebaseUpdated;
  bool alarmRinging;
  uint8_t colorRGB[4][3];
  String espid;
  String fileName;
  String userKey;

  //functions
  bool isTimeToRing();
  AlarmInfo clone();
};

#endif
