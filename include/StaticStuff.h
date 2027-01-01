#include <FastLED.h>

#ifndef StaticStuff_H
#define StaticStuff_H

#define NUM_LEDS 120
#define DATA_PIN 23

// Switches the 12 V supply of the LED strip. Active high, so it is off while the ESP32 boots.
#define RELAY_PIN 32

CRGB leds[NUM_LEDS];

#endif