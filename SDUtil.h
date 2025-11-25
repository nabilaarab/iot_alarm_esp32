#ifndef SD_UTIL_H
#define SD_UTIL_H

#include <Adafruit_NeoPixel.h>
#include <iostream>
#include <vector>
using namespace std;

class SDUtil
{
public:
  // Constructeurs
  SDUtil();

  // variables
  static String esp_id;

  // fonctions
  static void initialize(int8_t CARDCS_val);
  static bool writeInfoWifi(String ssid, String password);
  static bool getIdESP();
  static bool getInfoWifi(String& ssid, String& password);
  static bool getInfoFirebase(String& api_key, String& database_url);
  static void removeAllMusic();
  
};

#endif
