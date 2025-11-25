#ifndef FIREBASE_MANAGER_H
#define FIREBASE_MANAGER_H


#include <iostream>
#include <vector>

using namespace std;
#include "AlarmInfo.h"

class FirebaseManager
{
public:
  // Constructeurs
  FirebaseManager();

  // variables
  static unsigned long time_ms_alarm;
  static unsigned long time_ms_mp3;
  static unsigned long time_ms_connexion;
  static unsigned long time_ms_alarm_stats;
  static unsigned long time_ms_increment_alarm_stats;
  static bool signupOK;
  static std::vector<AlarmInfo> alarms;

  // fonctions
  static void initialize();
  static void readAlarm();
  static void readAlarmColor( AlarmInfo& alarmInfo, String value );
  static void readAlarmRingDays( AlarmInfo& alarmInfo, String value );
  static void readAudioMP3();
  static void downloadFileMp3(String user_key, int16_t audio_id, String url);
  static bool readConfigConnexion(String& wifi_ssid, String& wifi_password);
  static uint16_t readAlarmStats(String user_key, bool get_answered_times, String date);
  static void writeIncrementAlarmStats(String user_key, bool get_answered_times);
};

#endif
