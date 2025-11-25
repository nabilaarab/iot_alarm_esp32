#ifndef WIFI_UTIL_H
#define WIFI_UTIL_H

#include <Arduino.h>
using namespace std;


class WifiUtil
{
public:
  // Constructeurs
  WifiUtil();

  // variables
  //...

  // fonctions
  static void initialize();
  static bool setWifiIdentifiersByFirebase();
  static bool setWifiIdentifiersDefault();
  static bool setWifiIdentifiers(String ssid, String password);
  static uint16_t getDayWeekHourMinute();
  static String getYearMonthDay();
  
};

#endif
