#include <Arduino.h>
void setup() {
  Serial.begin(115200);
  thisFunctionDoesNotExist(123);
}
void loop() {
  nonExistentVariable = 42;
}