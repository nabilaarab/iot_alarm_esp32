#include "SoundPlayMusic.h"

using namespace std;

#define VOLUME_LEVEL 10
#define FILE_PATH_DEFAULT "/music/default.mp3"

#define VS1053_RESET -1
#define VS1053_CS 32
#define VS1053_DCS 33
#define VS1053_DREQ 15
#define CARDCS 14

Adafruit_VS1053_FilePlayer SoundPlayMusic::music_player(VS1053_RESET, VS1053_CS, VS1053_DCS, VS1053_DREQ, CARDCS);
bool SoundPlayMusic::stopAlarmMusic;

SoundPlayMusic::SoundPlayMusic(){}

void SoundPlayMusic::initialize()
{
  while (!Serial) { delay(1); }
  delay(500);
  Serial.println(F("\n\nAdafruit VS1053 Feather Test"));

  if (!music_player.begin()) { // initialise the music player
     Serial.println(F("Couldn't find VS1053, do you have the right pins defined?"));
     while (1);
  }

  Serial.println(F("VS1053 found"));
  
  //music_player.sineTest(0x44, 500);    // Make a tone to indicate VS1053 is working

  // Set volume for left, right channels. lower numbers == louder volume!
  music_player.setVolume(VOLUME_LEVEL,VOLUME_LEVEL);
}

void SoundPlayMusic::turnOff()
{
  stopAlarmMusic = true;
}

void SoundPlayMusic::playMusic(String file_name)
{
  stopAlarmMusic = false;
  String file_name_read;
  if (music_player.stopped()) {
    if(SD.exists(file_name))
    {
      file_name_read = file_name.c_str();
    }else
    {
      file_name_read = FILE_PATH_DEFAULT;
    }
  }

  for( ;; )
  {
    if (music_player.stopped()) {
      Serial.println(F("Done playing music"));
      music_player.startPlayingFile(file_name_read.c_str());
    }
    if( stopAlarmMusic )
    {
      music_player.stopPlaying();
      return;
    }

    music_player.feedBuffer();
    Serial.print(F(":"));
    vTaskDelay(5);
  }
}





