#include <Arduino.h>
#include <WiFi.h>
#include <FirebaseESP32.h>
#include <ArduinoJson.h>

//Provide the token generation process info.
#include "addons/TokenHelper.h"
//Provide the RTDB payload printing info and other helper functions.
#include "addons/RTDBHelper.h"
#include "FirebaseManager.h"
#include "AlarmInfo.h"
#include "WifiUtil.h"
#include "SDUtil.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPI.h>
#include <SD.h>

// Insert Firebase project API Key
#define API_KEY_DEFAULT "AIzaSyCdEdQJrrp02YfzHaI-FlPskuxVgvTldCY"

// Insert RTDB URLefine the RTDB URL */
#define DATABASE_URL_DEFAULT "https://esp32-alarmdisco-default-rtdb.europe-west1.firebasedatabase.app/" 

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
bool FirebaseManager::signupOK;
unsigned long FirebaseManager::time_ms_alarm;
unsigned long FirebaseManager::time_ms_mp3;
unsigned long FirebaseManager::time_ms_connexion;
unsigned long FirebaseManager::time_ms_alarm_stats;
unsigned long FirebaseManager::time_ms_increment_alarm_stats;

std::vector<AlarmInfo> FirebaseManager::alarms;

//Define Firebase Data object
FirebaseManager::FirebaseManager(){}

void FirebaseManager::initialize()
{
  // Au début il n'y a aucune connexion
  signupOK = false;

  // Initialisation des variables de temps
  time_ms_alarm = 0;
  time_ms_mp3 = 0;
  time_ms_connexion = 0;
  time_ms_alarm_stats = 0;
  time_ms_increment_alarm_stats = 0;

  String apiKey = API_KEY_DEFAULT;
  String databaseURL = DATABASE_URL_DEFAULT;

  if( !SDUtil::getInfoFirebase(apiKey, databaseURL) )
  {
    Serial.println("Unable to get the config about firebase, we use default config !");
  }

  /* Assign the api key (required) */
  config.api_key = apiKey;

  /* Assign the RTDB URL (required) */
  config.database_url = databaseURL;

  /* Sign up */
  if (Firebase.signUp(&config, &auth, "", "")){
    Serial.println("ok");
    signupOK = true;
  }
  else{
    Serial.printf("%s\n", config.signer.signupError.message.c_str());
  }

  /* Assign the callback function for the long running token generation task */
  config.token_status_callback = tokenStatusCallback; //see addons/TokenHelper.h
  
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  while (!Firebase.ready()) {
    Serial.println("WAIT CONNEXION OK");
        delay(500);
    }
}

bool FirebaseManager::readConfigConnexion(String& wifi_ssid, String& wifi_password)
{
  for( ;; )
  {
    if( (Firebase.ready() && signupOK && (millis() - time_ms_connexion > 15000 || time_ms_connexion == 0)) )
    {
      time_ms_connexion = millis();
      
      Serial.println("Récupération des identifiants Wifi depuis Firebase...");
      if(!Firebase.get( fbdo, "esp/esp_" + SDUtil::esp_id ))
      {
        Serial.println("Impossible de lire les identifiants firebase !");
        return false;;
      }
      FirebaseJson json = fbdo.jsonObject();
      size_t count = json.iteratorBegin();

      for (size_t i = 0; i < count; i++)
      {
        FirebaseJson::IteratorValue value = json.valueAt(i);
        
        if( value.key.startsWith("WIFI_PASSWORD") )
        {
          wifi_password = value.value.substring(1, value.value.length() - 1);
        }else if( value.key == "WIFI_SSID" )
        {
          wifi_ssid = value.value.substring(1, value.value.length() - 1);
        }
      }
      
      return true;
    }else
    {
      Firebase.begin(&config, &auth);
      Firebase.reconnectWiFi(true);
      vTaskDelay(25);
    }
  }
}

void FirebaseManager::readAudioMP3()
{
  Serial.println("Mise à jour des fichiers MP3...");
  for( ;; )
  {
    if( (Firebase.ready() && signupOK && (millis() - time_ms_mp3 > 15000 || time_ms_mp3 == 0)) )
    {
      Serial.println("Lecture de la BDD MP3...");
      time_ms_mp3 = millis();
      if(!Firebase.get( fbdo, "audio_files" ))
      {
        Serial.println(F("Impossible de lire les données audios dans la BDD"));
        return;
      }
      FirebaseJson json = fbdo.jsonObject();

      size_t count = json.iteratorBegin();
      int16_t audioNum = -1;
      Serial.println("Récupération des informations et téléchargement des fichiers...");

      // Données
      String userkeyAssign = "";
      String userkey = "";
      String url = "";
      int16_t idAudio = 0;

      for (size_t i = 0; i < count; i++)
      {
        FirebaseJson::IteratorValue value = json.valueAt(i);

        if( value.key.startsWith("user_") )
        {
          userkey = value.key.substring(5);
        }else if( value.key.startsWith("audiofile_") )
        {
          if( audioNum >= 0 )
          {
            Serial.print("Téléchargement de ");
            Serial.println(url);
            downloadFileMp3( userkeyAssign, idAudio, url.substring(1, url.length() - 1) );
          }
          userkeyAssign = userkey.c_str();
          audioNum++;
        }else if( value.key == "audio_file_id" )
        {
          idAudio = static_cast<uint8_t>( value.value.toInt() );
        }else if( value.key == "url" )
        {
          url = value.value;
        }
      }
      
      if( audioNum >= 0 )
      {
        Serial.print("Téléchargement de ");
        Serial.println(url);
        downloadFileMp3( userkey, idAudio, url.substring(1, url.length() - 1) );
      }

      break;
    }else
    {
      Serial.print(F(","));
      Firebase.begin(&config, &auth);
      Firebase.reconnectWiFi(true);
      vTaskDelay(25);
    }
  }
}
void FirebaseManager::downloadFileMp3(String user_key, int16_t audio_id, String url)
{
  String fileName = "/music/" + user_key + "_" + String(audio_id) + ".mp3";
  if( SD.exists(fileName.c_str()) )
  {
    Serial.println("File already download");
    return;
  }
  HTTPClient http;

  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
    Serial.println("Connexion au Wi-Fi en cours...");
  }

  http.begin(url);
  int httpCode = http.GET();
  const size_t bufferSize = 128;
  uint8_t buffer[bufferSize];
  String fileNameDownloading = "/music/downloading_" + user_key + "_" + String(audio_id) + ".mp3";
  if( SD.exists(fileNameDownloading.c_str()) )
  {
    SD.remove(fileNameDownloading.c_str());
  }

  if (httpCode == HTTP_CODE_OK) {

    File file = SD.open(fileNameDownloading.c_str(), FILE_WRITE);
    if (file) {
        vTaskDelay(10);
        http.writeToStream(&file);

        file.close();

        SD.rename(fileNameDownloading.c_str(), fileName.c_str());
        Serial.println("File downloaded and saved to SD card");
    } else {
        Serial.println("Error opening file on SD card");
    }
  } else {
      Serial.printf("HTTP Error: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
}

void FirebaseManager::readAlarm()
{
  for( ;; )
  {
    if( (Firebase.ready() && signupOK && (millis() - time_ms_alarm > 15000 || time_ms_alarm == 0)) )
    {
      time_ms_alarm = millis();
      
      if(!Firebase.get( fbdo, "alarms"))
      {
        Serial.println("Impossible de récupérer les alarms !");
        Firebase.begin(&config, &auth);
        Firebase.reconnectWiFi(true);
        return;
      }
      
      FirebaseJson json = fbdo.jsonObject();

      size_t count = json.iteratorBegin();
      int16_t alarmNum = -1;
      String userkey = "";
      
      alarms.clear();
      for (size_t i = 0; i < count; i++)
      {
        FirebaseJson::IteratorValue value = json.valueAt(i);
        
        if( value.key.startsWith("user_") )
        {
          userkey = value.key.substring(5);
        }else if( value.key.startsWith("alarm_") )
        {
          alarmNum++;
          alarms.push_back(AlarmInfo());
          alarms[alarmNum].userKey = userkey.c_str();
        }else if( value.key == "audio_file_id" )
        {
          alarms[alarmNum].audio_id = static_cast<uint16_t>(value.value.toInt());
        }else if( value.key == "display_mode_id" )
        {
          alarms[alarmNum].typeLedAnimation = static_cast<uint16_t>(value.value.toInt());
          Serial.print(F("type animation : "));
          Serial.println(alarms[alarmNum].typeLedAnimation);
        }else if( value.key == "hour" )
        {
          alarms[alarmNum].hour = static_cast<uint8_t>(value.value.toInt());
          Serial.print(F("alarm hour : "));
          Serial.println(alarms[alarmNum].hour);
        }else if( value.key == "is_active" )
        {
          alarms[alarmNum].isActive = false;
          if( value.value == "true" )
          {
            alarms[alarmNum].isActive = true;
          }
        }else if( value.key == "is_esp_alarm" )
        {
          alarms[alarmNum].is_esp_alarm = false;
          if( value.value == "true" )
          {
            alarms[alarmNum].is_esp_alarm = true;
          }
        }else if( value.key == "led_colors" )
        {
          Serial.print(F("alarm led_colors : "));
          Serial.println( value.value.c_str() );
          readAlarmColor( alarms[alarmNum], value.value );
        }else if( value.key == "minute" )
        {
          alarms[alarmNum].minute = static_cast<uint8_t>(value.value.toInt());
          Serial.print(F("alarm minute : "));
          Serial.println(alarms[alarmNum].minute);
        }else if( value.key == "ring_days" )
        {
          Serial.print(F("alarm ring days : "));
          Serial.println(value.value);
          readAlarmRingDays( alarms[alarmNum], value.value );
        }else if( value.key == "esp_id" )
        {
          alarms[alarmNum].espid = value.value;
        }
      }

      // Sortir de la boucle
      break;
    }else
    {
      Serial.print(",");
      Firebase.begin(&config, &auth);
      Firebase.reconnectWiFi(true);
      vTaskDelay(25);
    }
  }
}

void FirebaseManager::readAlarmColor( AlarmInfo& alarmInfo, String value ) {
    String cleanedString = value;
    // Supprimez les crochets ouvrants, fermants et les espaces de la chaîne JSON
    cleanedString.replace("[", "");
    cleanedString.replace("]", "");
    cleanedString.replace(" ", "");

    String values[12];
    for(int i = 0 ; i < 12 ; i++)
    {
      values[i] = "0";
    }
    int numValues = 0;
    int startIndex = 0;
    for (size_t i = 0; i < cleanedString.length(); i++) {
        char c = cleanedString[i];
        if (c == ',') {
            values[numValues] = cleanedString.substring(startIndex, i);
            //Serial.println(values[numValues]);
            startIndex = i + 1;
            numValues++;
        }
    }

    // Récupérez la dernière valeur après la dernière virgule
    values[numValues] = cleanedString.substring(startIndex);
    //Serial.println(values[numValues]);

    // Convertissez les valeurs de String en uint8_t et stockez-les dans colorsRGB
    for (int i = 0; i < 12; ++i) {
        alarmInfo.colorRGB[i / 3][i % 3] = static_cast<uint8_t>(values[i].toInt());
    }
}

void FirebaseManager::readAlarmRingDays( AlarmInfo& alarmInfo, String value )
{
  String cleanedString = value;
  cleanedString.replace("[", "");
  cleanedString.replace("]", "");
  cleanedString.replace(" ", "");

  unsigned int length = cleanedString.length();
  int numValues = 0;
  int startIndex = 0;
  for (size_t i = 0; i < length; i++) {
    char c = cleanedString[i];
    if (c == ',' || i == length - 1) {
        alarmInfo.daysOfWeek[numValues] = false;
        if(cleanedString.substring(startIndex, i) == "true" || (i == length - 1)&&(cleanedString.substring(startIndex, i + 1) == "true") )
        {
          alarmInfo.daysOfWeek[numValues] = true;
        }
        startIndex = i + 1;
        numValues++;
    }
  }
}

uint16_t FirebaseManager::readAlarmStats(String user_key, bool get_answered_times, String date)
{
  String answered_or_not  = "unanswered_times";
  if( get_answered_times )
  {
    answered_or_not = "answered_times";
  }

  for( ;; )
  {
    if (Firebase.ready() && (millis() - time_ms_alarm_stats > 15000 || time_ms_alarm_stats == 0))
    {
      time_ms_alarm_stats = millis();
      FirebaseData data;
      
      if(!Firebase.get(fbdo, "users/user_" + user_key + "/ring_stats/" + date + "/" + answered_or_not))
      {
        return 0;
      }

      if(fbdo.stringData().isEmpty()) {
        Serial.println("L'élément n'existe pas dans la base de données.");
        return 0;
      }

      return fbdo.intData();
    }else{
      Serial.print(";");
      Firebase.begin(&config, &auth);
      Firebase.reconnectWiFi(true);
      vTaskDelay(25);
    }
  }
}

void FirebaseManager::writeIncrementAlarmStats(String user_key, bool get_answered_times)
{
  String date = WifiUtil::getYearMonthDay();
  uint16_t value = readAlarmStats(user_key, get_answered_times, date);

  String answered_or_not  = "unanswered_times";
  if( get_answered_times )
  {
    answered_or_not = "answered_times";
  }
  
  for( ;; )
  {
    if (Firebase.ready() && (millis() - time_ms_increment_alarm_stats > 15000 || time_ms_increment_alarm_stats == 0))
    {
      time_ms_increment_alarm_stats = millis();
      if(Firebase.setInt(fbdo, "users/user_" + user_key + "/ring_stats/" + date + "/" + answered_or_not, value + 1))
      {
        return;
      }else
      {
        Serial.print(";");
        Firebase.begin(&config, &auth);
        Firebase.reconnectWiFi(true);
        vTaskDelay(25);
      }
    }
  }
}























