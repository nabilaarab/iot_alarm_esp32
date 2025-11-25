#ifndef STICK_LED_H
#define STICK_LED_H

#include <Adafruit_NeoPixel.h>
#include <iostream>
#include <vector>
using namespace std;
#include "AlarmInfo.h"

class StickLed
{
public:
  // Constructeurs
  StickLed();  
  //~StickLed();

  // variables
  //static Adafruit_NeoPixel stickLeds[4];
  //static std::vector<Adafruit_NeoPixel> stickLeds;
  static Adafruit_NeoPixel stickLeds[4];
  static uint16_t sensorVal;
  static uint8_t brightness;
  static uint8_t inputLuminosity;
  static bool stopAlarmStickLed;

  // fonctions
  static void initialize(Adafruit_NeoPixel sticksLeds[4], uint8_t INPUT_LUMINOSITY);
  static void turnOff();
  static void stickLedsRunning( AlarmInfo alarmInfo );
  static void lightingOneByOne(int colorsRGB[3], int delayVal);
  static void lightingBySquare( int colorsRGB_1[3], int colorsRGB_2[3], int delayVal);
  static void lightingFlag( int colorsRGB_1[3], int colorsRGB_2[3], int colorsRGB_3[3], int delayVal );
  static void lightingOneColor(int colorsRGB[3]);
  static void putColorPixel( int numStick, int numPixel, int colorsRGB[3], int delayVal );
  static void lightingData( int colorsRGB[40][3], int delayVal);
  static void setBrightness(uint8_t brightness);
  uint8_t convertUint16ToUint8(uint16_t value);
  static void adjustBrightness();
  
};

#endif
