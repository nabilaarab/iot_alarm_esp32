#include <Arduino.h>
#include <stdlib.h>
#ifdef __AVR__
#include <avr/power.h> // Required for 16 MHz Adafruit Trinket
#endif

#include "SoundPlayMusic.h"
#include "StickLed.h"
#include "FirebaseManager.h"
#include "AlarmInfo.h"
#include "SDUtil.h"
#include "WifiUtil.h"

#define NUMPIXELS 16 
#define DELAYVAL 75
#define NB_STICKS 4

#define STICKLED_1 26
#define STICKLED_2 25
#define STICKLED_3 22
#define STICKLED_4 23

Adafruit_NeoPixel sticksLeds[4] = {
  Adafruit_NeoPixel(NUMPIXELS, STICKLED_1, NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUMPIXELS, STICKLED_2, NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUMPIXELS, STICKLED_3, NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(NUMPIXELS, STICKLED_4, NEO_GRB + NEO_KHZ800)
};


SemaphoreHandle_t semTasks[5];

#define CARDCS 14
#define INPUT_LUMINOSITY A4
#define INPUT_BUTTON A2

//StickLed stickLeds(sticksLeds, INPUT_LUMINOSITY);
AlarmInfo alarmInfoRinging;
uint8_t buttonState = 0; 
uint16_t alarmRingNum = 0;
bool display = true;
bool launchUpdatingMp3 = false;

void setup() {
  Serial.begin( 115200 );

  // Initalisation du bouton
  pinMode(INPUT_BUTTON, INPUT);
  pinMode(INPUT_LUMINOSITY, INPUT);

  // Initialisation des sémaphores
  semTasks[0] = xSemaphoreCreateBinary();
  semTasks[1] = xSemaphoreCreateBinary();
  semTasks[2] = xSemaphoreCreateBinary();
  semTasks[3] = xSemaphoreCreateBinary();

  //Initialisation des stickLeds
  StickLed::initialize(sticksLeds, INPUT_LUMINOSITY);

  //Mise en place d'une couleur pour signaler que l'ESP démarre !
  int colorsRGB_YELLOW[3] = {255, 255, 0};
  StickLed::lightingOneColor(colorsRGB_YELLOW);

  // Initialisation de la carte VS1053
  SoundPlayMusic::initialize();

  // Initialisation de la carte SD
  SDUtil::initialize(CARDCS);
  xTaskCreatePinnedToCore(vATaskButton, "vATaskButton", 8192, NULL, 3, NULL, 0);

  // Récupération de l'id de l'esp32
  SDUtil::getIdESP();

  // Initialisation du Wifi
  WifiUtil::initialize();

  // Initialisation de la connexion avec Firebase
  FirebaseManager::initialize();

  // Initialisaion des tâches
  xTaskCreatePinnedToCore(vATaskSound, "vATaskSound", 8192, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(vATaskStickLeds, "vATaskStickLeds", 8192, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(vATaskCheckIfMustRing, "vATaskCheckIfMustRing", 8192, NULL, 3, NULL, 0);

  // Fin du démarrage !
  int colorsRGB_GREEN[3] = {0, 255, 0};
  StickLed::lightingOneColor(colorsRGB_GREEN);
  delay(1000);
  StickLed::turnOff();
}

void loop() {
  communicationFirebase();
}

void stopAlarm()
{
  // On arrête la sonnerie
  alarmInfoRinging.alarmRinging = false;

  // Update Firebase
  alarmInfoRinging.firebaseUpdated = false;

  // Fin des stickLeds
  StickLed::stopAlarmStickLed = true;

  //Fin de la musique
  SoundPlayMusic::stopAlarmMusic = true;
}

void alarmRinging(uint16_t timeSecondRing)
{
  //Configuration de base
  StickLed::stopAlarmStickLed = false;
  SoundPlayMusic::stopAlarmMusic = false;
  alarmInfoRinging.firebaseUpdated = true;
  alarmInfoRinging.res_user_answered = false;
  alarmInfoRinging.alarmRinging = true;

  // On lance tout, l'alarme commence !
  xSemaphoreGive( semTasks[0] );
  xSemaphoreGive( semTasks[1] );

  // Attente de 90 secondes
  if(timeSecondRing != 0)
  {
    for(uint32_t i = 1 ; i <= 100*timeSecondRing ; i++)
    {
      if( i == 100*timeSecondRing)
      {
        stopAlarm();
        break;
      }else if(!alarmInfoRinging.alarmRinging)
      {
        break;
      }
      vTaskDelay(10);
    }
  }
  
 
  // On attend que tout s'arrête 
  xSemaphoreTake( semTasks[2], portMAX_DELAY );
  xSemaphoreTake( semTasks[3], portMAX_DELAY );
}

void communicationFirebase()
{
  unsigned long timeUpdateMP3 = 0;
  unsigned long timeReadAlarm = 0;
  for( ;; )
  {

    // Récupération des alarmes existantes
    if(timeReadAlarm == 0 || millis() - timeReadAlarm > 20000)
    {
      Serial.println("Récupération des alarmes...");
      FirebaseManager::readAlarm();
      timeReadAlarm = millis();
    }
    
    // On met dans Firebase l'info comme quoi l'utilisateur a répondu ou non
    if(!alarmInfoRinging.firebaseUpdated)
    {
      Serial.println("Incrémentation de la mise à jour de l'alarme...");
      FirebaseManager::writeIncrementAlarmStats(alarmInfoRinging.userKey.c_str(), alarmInfoRinging.res_user_answered);
      alarmInfoRinging.firebaseUpdated = true;
    }

    // Mise à jour des fichiers MP3 toutes les 30 secondes
    if(launchUpdatingMp3)
    {
      Serial.println("Récupération des fichiers de musiques...");
      FirebaseManager::readAudioMP3();
      vTaskDelay(1000);
      StickLed::turnOff();
      ESP.restart();
    }
    
    Serial.print(",");
    vTaskDelay(1000);
  }
}

void vATaskCheckIfMustRing(void *pvParameters)
{
  for( ;; )
  {
    for(uint16_t i = 0 ; i < FirebaseManager::alarms.size() ; i++)
    {
      if( FirebaseManager::alarms[i].isTimeToRing() )
      {
        // On prend l'info de l'alarme en train de sonner
        alarmInfoRinging = FirebaseManager::alarms[i].clone();

        // On fait sonner l'alarme
        Serial.println("ALARM RINGING...");
        alarmRingNum = i;
        alarmRinging(120);

        //Empêcher la sonnerie de sonner à nouveau [À voir]
        do{
          vTaskDelay(1000);
        }while( FirebaseManager::alarms[i].isTimeToRing() );
      }
    }

    Serial.print(".");
    vTaskDelay(1000);
  }
}

void vATaskSound(void *pvParameters)
{
  String file_name = "";
  for( ;; )
  {
    xSemaphoreTake( semTasks[1], portMAX_DELAY );

    file_name = "/music/" + String(FirebaseManager::alarms[alarmRingNum].userKey.c_str()) + "_" + String(FirebaseManager::alarms[alarmRingNum].audio_id) + ".mp3";
    SoundPlayMusic::playMusic(file_name);

    xSemaphoreGive( semTasks[2] );
  }
}

void vATaskStickLeds(void *pvParameters)
{
  for( ;; )
  {
    xSemaphoreTake( semTasks[0], portMAX_DELAY );

    StickLed::stickLedsRunning(FirebaseManager::alarms[alarmRingNum]);
    
    xSemaphoreGive( semTasks[3] );
  }
}

void vATaskButton(void *pvParameters)
{
  uint8_t state;
  uint16_t time;
  int colorsRGB_BLUE[3] = {0, 0, 255};
  int colorsRGB_ORANGE[3] = {255, 165, 0};
  int colorsRGB_RED[3] = {255, 0, 0};
  for( ;; )
  {
    if(digitalRead(INPUT_BUTTON) == HIGH)
    {
      state = 0;
      time = 0;
      do
      {
        if(time <= 3000)
        {
          if(state != 1)
          { 
            //Eteindre l'alarme
            alarmInfoRinging.res_user_answered = true;
            stopAlarm();
            state = 1;
          }
        }else if(time <= 6000)
        {
          if( state != 2)
          {
            //Allumer les sticks en orange
            StickLed::lightingOneColor(colorsRGB_BLUE);
            //soundPlayMusic.music_player.sineTest(0x22, 500);
            state = 2;
          }
        }else if(time <= 9000)
        {
          if( state != 3)
          {
            //Allumer les sticks en orange
            StickLed::lightingOneColor(colorsRGB_ORANGE);
            //soundPlayMusic.music_player.sineTest(0x22, 500);
            state = 3;
          }
        }else
        {
          if(state != 4)
          {
            //Allumer les sticks en rouge
            StickLed::lightingOneColor(colorsRGB_RED);
            //soundPlayMusic.music_player.sineTest();
            state = 4;
          }
        }
        //Empêcher le débordement au bout d'environ 65 secondes
        if( time <= 60000)
        {
          time++;
        }
        vTaskDelay( 1 );
      }while( digitalRead(INPUT_BUTTON) == HIGH );

      // Execution de l'action associé
      actionButton(state);
    }
    
    vTaskDelay(5);
  }
}

void actionButton( uint8_t state )
{
  switch( state )
  {
    case 1:
      Serial.println("Action boutton -> stop alarme");
      break;
    case 2:
      Serial.println("Action boutton -> Mise à jour des musiques");
      Serial.println("Suppression de toutes les musiques...");
      SDUtil::removeAllMusic();
      launchUpdatingMp3 = true;
      break;
    case 3:
      Serial.println("Action boutton -> changement de wifi");
      // Mettre les identifiants d'un autre Wifi
      
      WifiUtil::setWifiIdentifiersByFirebase();
      vTaskDelay(1500);
      StickLed::turnOff();
      Serial.println("Redémarrage de l'ESP32");
      ESP.restart();
      break;
    case 4:
      Serial.println("Action boutton -> remise du wifi de base");
      // Remettre les identifiants de base
      WifiUtil::setWifiIdentifiersDefault();
      vTaskDelay(1500);
      StickLed::turnOff();
      Serial.println("Redémarrage de l'ESP32");
      ESP.restart();
      break;
    default:
      Serial.println("Action boutton -> inconnue");
      break;
  }
}

