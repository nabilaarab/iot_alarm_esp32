#ifndef SOUND_PLAY_MUSIC_H
#define SOUND_PLAY_MUSIC_H

#include <iostream>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_VS1053.h>

using namespace std;

class SoundPlayMusic
{
public:
  // Constructeurs
  SoundPlayMusic();

  // variables
  static Adafruit_VS1053_FilePlayer music_player;
  static bool stopAlarmMusic;

  // fonctions
  static void initialize();
  static void turnOff();
  static void playMusic(String file_name);
};


#endif