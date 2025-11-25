#include "WifiUtil.h"
#include "SDUtil.h"
#include "FirebaseManager.h"
#include <WiFi.h>
#include <string>
using namespace std;

WifiUtil::WifiUtil(){}

void WifiUtil::initialize()
{
  String wifissid = "esp-" + SDUtil::esp_id;
  String wifipassword;
  while(!SDUtil::getInfoWifi(wifissid, wifipassword))
  {
    vTaskDelay(500);
  }

  
  WiFi.begin(wifissid, wifipassword);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED){
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());

  //To get time
  const char* ntpServer = "pool.ntp.org";
  const long  gmtOffset_sec = 3600;
  const int   daylightOffset_sec = 3600;
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
}

bool WifiUtil::setWifiIdentifiersDefault()
{
  if( !SDUtil::writeInfoWifi("alarm-" + SDUtil::esp_id, "") )
  {
    return false;
  }
  return true;
}

bool WifiUtil::setWifiIdentifiersByFirebase()
{
  String wifi_ssid;
  String wifi_password;
  if(!FirebaseManager::readConfigConnexion(wifi_ssid, wifi_password))
  {
    Serial.println("Unable to read new wifi into firebase !");
    return false;
  }
  if( !SDUtil::writeInfoWifi(wifi_ssid, wifi_password) )
  {
    return false;
  }

  return true;
}

bool WifiUtil::setWifiIdentifiers(String ssid, String password)
{
  if(!SDUtil::writeInfoWifi(ssid.c_str(), password.c_str()))
  {
    Serial.println("Unable to write new wifi into SD !");
    return false;
  }

  initialize();
  return true;
}

uint16_t WifiUtil::getDayWeekHourMinute()
{
  struct tm timeinfo;
  
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return -1;
  }

  uint8_t wday = timeinfo.tm_wday - 1;
  if( timeinfo.tm_wday == 0 )
  {
    wday = 6;
  }
  
  return wday*10000 + timeinfo.tm_hour*100 + timeinfo.tm_min;
}

String WifiUtil::getYearMonthDay()
{
  struct tm timeinfo;
  String date = "";
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return date;
  }
  date = String(timeinfo.tm_year + 1900) + "_";
  if(timeinfo.tm_mon + 1 < 10)
  {
    date += "0";
  }
  date += String(timeinfo.tm_mon + 1) + "_";
  if(timeinfo.tm_mday < 10)
  {
    date += "0";
  }
  date += String(timeinfo.tm_mday);

  return date;
}












