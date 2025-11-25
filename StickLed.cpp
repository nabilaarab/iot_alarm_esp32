#include <Arduino.h>

#include <Adafruit_NeoPixel.h>
#include <stdlib.h>
#ifdef __AVR__
#include <avr/power.h> // Required for 16 MHz Adafruit Trinket
#endif
#include "StickLed.h"
using namespace std;

#define NUMPIXELS 10

Adafruit_NeoPixel StickLed::stickLeds[4];
uint16_t StickLed::sensorVal;
uint8_t StickLed::brightness;
uint8_t StickLed::inputLuminosity;
bool StickLed::stopAlarmStickLed;

StickLed::StickLed() {
  
}

void StickLed::initialize(Adafruit_NeoPixel sticksLeds[4], uint8_t INPUT_LUMINOSITY)
{
  inputLuminosity = INPUT_LUMINOSITY;
  stopAlarmStickLed = true;
  sensorVal = 0;
  brightness = 0;


  
  for(int i = 0 ; i < 4 ; i++)
  {
    stickLeds[i] = sticksLeds[i];
    stickLeds[i].begin();

    //Eteindre les leds si elles sont allumés de base
    stickLeds[i].clear();
    stickLeds[i].show();
  }
}

void StickLed::adjustBrightness() {
  sensorVal = analogRead(inputLuminosity);

  // Effectuer la division avant l'addition et le masquage
  if(sensorVal / 15 > 175)
  {
    brightness = 180;
  }else
  {
    brightness = (sensorVal / 15) + 5;
  }

  //setBrightness();
}

void StickLed::stickLedsRunning( AlarmInfo alarmInfo )
{
  int colorsRGB[4][3];
  for (size_t i = 0; i < 4; ++i) {
    for (size_t j = 0; j < 3; ++j) {
      colorsRGB[i][j] = alarmInfo.colorRGB[i][j];
    }
  }
  
  for( ;; )
  {
    switch ( alarmInfo.typeLedAnimation )
    {
      case 0:
        lightingBySquare( colorsRGB[0], colorsRGB[1], 25 );
        break;
      case 1:
        lightingFlag( colorsRGB[0], colorsRGB[1], colorsRGB[2], 40 );
        break;
      case 2:
        lightingFlag( colorsRGB[0], colorsRGB[0], colorsRGB[0], 50 );
        break;
      default:
        Serial.println("NOTHING");
        break;
    }

    if( stopAlarmStickLed )
    {
      break;
    }
  }

  turnOff();
}

void StickLed::turnOff()
{
  for(int i = 0 ; i < 4 ; i++)
  {
    stickLeds[i].clear();
    stickLeds[i].show();
  }
}

void StickLed::lightingFlag( int colorsRGB_1[3], int colorsRGB_2[3], int colorsRGB_3[3], int delayVal )
{
  // turn off
  turnOff();

  // couleur 1
  for(int j = 0 ; j < 10 ; j++)
  {
    for(int i = 0 ; i < 4 ; i++)
    {
      if( j < 3 ){
        putColorPixel( i, j, colorsRGB_1, 0 );
      }else if(j < 7){
        putColorPixel( i, j, colorsRGB_2, 0 );
      }else{
        putColorPixel( i, j, colorsRGB_3, 0 );
      }
      
    }
    vTaskDelay( delayVal );
  }
  vTaskDelay( delayVal );
}

void StickLed::putColorPixel( int numStick, int numPixel, int colorsRGB[3], int delayVal )
{
  adjustBrightness();
  //stickLeds[numStick].setPixelColor(numPixel, stickLeds[numStick].Color(brightness * colorsRGB[0] / 255, brightness * colorsRGB[1] / 255, brightness * colorsRGB[2] / 255));
  stickLeds[numStick].setPixelColor(numPixel, (brightness * colorsRGB[0])/255,  (brightness * colorsRGB[1])/255, (brightness * colorsRGB[2])/255);
  stickLeds[numStick].show();
  if(delayVal > 0 )
  {
    vTaskDelay(delayVal);
    //delay( delayVal );
  }
}
/*
uint8_t StickLed::convertUint16ToUint8(uint16_t value) {
  if(value > 255)
  {
    return 255;
  }
  uint8_t lowByte = static_cast<uint8_t>(value & 0xFF);
  return lowByte;
}*/

void StickLed::setBrightness(uint8_t brightness)
{
  for(int i = 0 ; i < 4 ; i++)
  {
    stickLeds[i].setBrightness(brightness);
    stickLeds[i].show();
  }
}


void StickLed::lightingOneByOne(int colorsRGB[3], int delayVal)
{
  // turn off
  turnOff();

  // couleur 1
  for(int j = 0 ; j < 10 ; j++)
  {
    for(int i = 0 ; i < 4 ; i++)
    {
      putColorPixel( i, j, colorsRGB, 0 );
    }
    vTaskDelay( delayVal );
  }
  vTaskDelay( delayVal );
}

void StickLed::lightingOneColor(int colorsRGB[3])
{
  for(int i = 0 ; i < 4 ; i++)
  {
    for(int j = 0 ; j < 10 ; j++)
    {
      putColorPixel( i, j, colorsRGB, 0 );
    }
  }
}



void StickLed::lightingData( int colorsRGB[40][3], int delayVal)
{
  for(int i = 0 ; i < 4 ; i++)
  {
    for(int j = 0 ; j < 10 ; j++)
    {
      putColorPixel(i, j, colorsRGB[i*10 + j ], delayVal);
    }
  }
}


void StickLed::lightingBySquare( int colorsRGB_1[3], int colorsRGB_2[3], int delayVal )
{
  //turn off
  turnOff();

  //line 1
  for(int i = 0 ; i < 4 ; i++)
  {
    putColorPixel( i, 0, colorsRGB_1, delayVal );
  }

  //last column
  for(int i = 0 ; i < 10 ; i++)
  {
    putColorPixel( 3, i, colorsRGB_1, delayVal );
  }

  // last line
  for(int i = 3 ; i >= 0 ; i--)
  {
    putColorPixel( i, 9, colorsRGB_1, delayVal );
  }

  // first line
  for(int i = 8 ; i >= 1 ; i--)
  {
    putColorPixel( 0, i, colorsRGB_1, delayVal );
  }
  
  // second line
  for(int i = 1 ; i < 4 - 1 ; i++)
  {
    putColorPixel( i, 1, colorsRGB_1, delayVal );
  }

  // avant-dernière column
  putColorPixel( 2, 2, colorsRGB_1, delayVal );
  for(int i = 3 ; i < 7 ; i++)
  {
    putColorPixel( 2, i, colorsRGB_2, delayVal );
  }

  for(int i = 7; i < 9 ; i++)
  {
    putColorPixel( 2, i, colorsRGB_1, delayVal );
  }

  // second column
  for(int i = 8 ; i > 6 ; i--)
  {
    putColorPixel( 1, i, colorsRGB_1, delayVal );
  }
  for(int i = 6 ; i > 2 ; i--)
  {
    putColorPixel( 1, i, colorsRGB_2, delayVal );
  }
  putColorPixel( 1, 2, colorsRGB_1, delayVal );

}
















