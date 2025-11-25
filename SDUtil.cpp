#include "SDUtil.h"
using namespace std;
#include <SD.h>

#define FILE_ESP_CONFIG "/config/esp.txt"
#define FILE_WIFI_CONFIG "/config/wifi.txt"
#define FILE_FIREBASE_CONFIG "/config/firebase.txt"

String SDUtil::esp_id;

SDUtil::SDUtil(){}

void SDUtil::initialize(int8_t CARDCS_val)
{
  Serial.println(F("Initialize SD"));
  
  while (!SD.begin(CARDCS_val)) {
    Serial.println(F("SD failed, or not present !"));
    vTaskDelay(1000);
  }
  Serial.println(F("SD OK !"));
}

bool SDUtil::writeInfoWifi(String ssid, String password)
{
	Serial.print("Write new info wifi to ");
	Serial.println(FILE_ESP_CONFIG);
	File myFile = SD.open(FILE_WIFI_CONFIG, FILE_WRITE);

	// if the file opened okay, write to it:
	if (myFile) {
		// write data
		myFile.print("WIFI_SSID:");
		myFile.println(ssid);
		myFile.print("WIFI_PASSWORD:");
		myFile.println(password);
		
		// close the file:
		myFile.close();
		Serial.println("writing done.");
    return true;
	} else {
		// if the file didn't open, print an error:
		Serial.println("error opening ");
		Serial.println(FILE_ESP_CONFIG);
    return false;
	}
}

bool SDUtil::getIdESP()
{
	Serial.print("Trying write info wifi to ");
	Serial.println(FILE_ESP_CONFIG);
	File myFile = SD.open(FILE_ESP_CONFIG);
  
	if (myFile){
    String content_file = "";
    int lastValue = 0;
    int value = 0;
    int available = myFile.available();
    while (available) {
      value = myFile.read();
      content_file += char(value);

      available = myFile.available();
      if( ( lastValue == 13 && value == 10 ) || available == 0 )
      {
        if( lastValue == 13 && value == 10 )
        {
          content_file = content_file.substring( 0, content_file.length() - 2 );
        }

        if(content_file.startsWith("ESP_ID:"))
        {
          content_file = content_file.substring(7);
          esp_id = content_file.c_str();
          Serial.print("ESP_ID:");
          Serial.println(esp_id);
        }

      lastValue = value;
      }
    }
    myFile.close();
    return true;
  } else {
    // if the file didn't open, print an error:
    Serial.print("error opening ");
    Serial.println(FILE_ESP_CONFIG);

    return false;
  }
}

bool SDUtil::getInfoWifi(String& ssid, String& password)
{
	Serial.print("Trying write info wifi to ");
	Serial.println(FILE_WIFI_CONFIG);
	File myFile = SD.open(FILE_WIFI_CONFIG);
  
	if (myFile){
    String content_file = "";
    int lastValue = 0;
    int value = 0;
    int available = myFile.available();
    while (available) {
      value = myFile.read();
      content_file += char(value);

      available = myFile.available();
      if( ( lastValue == 13 && value == 10 ) || available == 0 )
      {
        if( lastValue == 13 && value == 10 )
        {
          content_file = content_file.substring( 0, content_file.length() - 2 );
        }

        if(content_file.startsWith("WIFI_SSID:"))
        {
          content_file = content_file.substring(10);
          ssid = content_file.c_str();
          Serial.print("WIFI_SSID:");
          Serial.println(ssid);
        }else if(content_file.startsWith("WIFI_PASSWORD:"))
        {
          content_file = content_file.substring(14);
          password = content_file.c_str();
          Serial.print("WIFI_PASSWORD:");
          Serial.println(password);
        }
        content_file = "";
      }

      lastValue = value;
    }

    myFile.close();

    return true;
    
  } else {
    // if the file didn't open, print an error:
    Serial.println("error opening config_connexion.txt");

    return false;
  }
}

void SDUtil::removeAllMusic()
{
  Serial.println("Suppression des musiques...");

  File dossier = SD.open("/music");
  File fichier = dossier.openNextFile();

  while (fichier) {
    String nomFichier = fichier.name();
    
    if (!nomFichier.equals("default.mp3")) {
      Serial.print("Suppression de : " + nomFichier);
      if(SD.remove("/music/" + nomFichier))
      {
        Serial.println(" -> OK");
      }else{
        Serial.println(" -> Failed");
      }
    }

    fichier = dossier.openNextFile();
  }
  Serial.println("Musiques supprimées...");
} 

bool SDUtil::getInfoFirebase(String& api_key, String& database_url)
{
	Serial.print("Get info about firebase from ");
	Serial.println(FILE_FIREBASE_CONFIG);
	File myFile = SD.open(FILE_FIREBASE_CONFIG);
  
	if (myFile) {
		String content_file = "";
		int lastValue = 0;
		int value = 0;
		int available = myFile.available();
		while (available) {
		  value = myFile.read();
		  content_file += char(value);

		  available = myFile.available();
		  if( ( lastValue == 13 && value == 10 ) || available == 0 )
		  {
			if( lastValue == 13 && value == 10 )
			{
			  content_file = content_file.substring( 0, content_file.length() - 2 );
			}

			if(content_file.startsWith("API_KEY:"))
			{
			  content_file = content_file.substring(8);
			  api_key = content_file.c_str();
			  Serial.print("API_KEY:");
			  Serial.println(api_key);
			}else if(content_file.startsWith("DATABASE_URL:"))
			{
			  content_file = content_file.substring(13);
			  database_url = content_file.c_str();
			  Serial.print("DATABASE_URL:");
			  Serial.println(database_url);
			}
			content_file = "";
		  }

		  lastValue = value;
		  
		}

		myFile.close();

		return true;
    
	} else {
		// if the file didn't open, print an error:
		Serial.print("error opening ");
		Serial.println(FILE_FIREBASE_CONFIG);

		return false;
	}
}