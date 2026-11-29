#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN 38
#define NUM_LEDS 1

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("NeoPixel test on GPIO38");
  strip.begin();
  strip.setPixelColor(0, strip.Color(255, 0, 0));
  strip.show();
  Serial.println("Red should be on GPIO38");
}

void loop() {}