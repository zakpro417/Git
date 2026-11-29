#include <Arduino.h>
#include <WiFi.h>

static unsigned long lastPrint = 0;
static int counter = 0;
const int testPin = 1; // безопасный GPIO для проверки мультиметром

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("=== ESP32-S3 Board Test ===");
  
  pinMode(testPin, OUTPUT);
  digitalWrite(testPin, LOW);
  
  // Попытка сканирования Wi‑Fi — проверка радиомодуля
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  int networks = WiFi.scanNetworks();
  Serial.print("WiFi scan: ");
  if (networks == 0) {
    Serial.println("no networks found (might be OK if there are none)");
  } else {
    Serial.print(networks);
    Serial.println(" networks found:");
    for (int i = 0; i < networks; ++i) {
      Serial.print("  ");
      Serial.println(WiFi.SSID(i));
    }
  }
  Serial.println("Test started. Toggling GPIO1 every second. Measure voltage on GPIO1 (should go 0->3.3V).");
}

void loop() {
  unsigned long now = millis();
  if (now - lastPrint >= 1000) {
    lastPrint = now;
    counter++;
    Serial.print("Tick ");
    Serial.print(counter);
    Serial.print(" - GPIO1 = ");
    bool state = (counter % 2 == 0);
    digitalWrite(testPin, state ? HIGH : LOW);
    Serial.println(state ? "HIGH" : "LOW");
  }
}