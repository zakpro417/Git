#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("LED test: GPIO38+48 full white");
  neopixelWrite(38, 255, 255, 255);
  neopixelWrite(48, 255, 255, 255);
  Serial.println("LED should be ON now");
}

void loop() {}