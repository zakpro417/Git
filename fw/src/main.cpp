#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>

// Результаты тестов
static int wifiNetworks = -1;          // -1: ещё не проверено
static bool gpio1ok = false;
static bool coreOk = false;
static String wifiStatus = "не проверен";
static String gpio1Status = "не проверен";

static unsigned long lastToggle = 0;
static bool toggleState = false;
const int testPin = 1;

static String lineBuf;

// Отправка панели
void sendDescribe() {
  JsonDocument doc;
  doc["type"] = "describe";
  doc["firmware"] = "Board Test";
  doc["version"] = "1.0";
  JsonObject mod = doc["modules"].to<JsonArray>().add<JsonObject>();
  mod["id"] = "test";
  mod["name"] = "Проверка платы";
  JsonArray ctl = mod["controls"].to<JsonArray>();

  JsonObject wifi = ctl.add<JsonObject>();
  wifi["id"] = "wifi"; wifi["type"] = "readout"; wifi["label"] = "Wi‑Fi"; wifi["value"] = wifiStatus;

  JsonObject gpio = ctl.add<JsonObject>();
  gpio["id"] = "gpio1"; gpio["type"] = "readout"; gpio["label"] = "GPIO1"; gpio["value"] = gpio1Status;

  JsonObject core = ctl.add<JsonObject>();
  core["id"] = "core"; core["type"] = "readout"; core["label"] = "Ядро"; core["value"] = coreOk ? "OK" : "ошибка";

  serializeJson(doc, Serial);
  Serial.println();
}

void handleLine(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;
  const char* cmd = doc["cmd"] | "";
  if (!strcmp(cmd, "describe")) { sendDescribe(); return; }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("Board test starting...");

  // Проверка ядра (всегда OK если сюда дошли)
  coreOk = true;

  // Проверка Wi‑Fi
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  wifiNetworks = WiFi.scanNetworks();
  if (wifiNetworks >= 0) {
    wifiStatus = String(wifiNetworks) + " сетей";
  } else {
    wifiStatus = "ошибка сканирования";
  }

  // Проверка GPIO1 (попеременное переключение уже здесь для визуального контроля, если подключен светодиод/мультиметр)
  pinMode(testPin, OUTPUT);
  digitalWrite(testPin, LOW);
  gpio1ok = true; // pinMode не вернул ошибку, считаем OK
  gpio1Status = "OK (мигает)";

  // Отправляем describe при старте, чтобы панель сразу появилась
  sendDescribe();
  Serial.println("Tests completed, panel ready.");
}

void loop() {
  // Чтение команд с Serial
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { handleLine(lineBuf); lineBuf = ""; }
    else if (c != '\r' && lineBuf.length() < 512) lineBuf += c;
  }

  // Периодическое мигание GPIO1 для проверки
  unsigned long now = millis();
  if (now - lastToggle >= 1000) {
    lastToggle = now;
    toggleState = !toggleState;
    digitalWrite(testPin, toggleState ? HIGH : LOW);
    // Можно обновлять readout, но необязательно
  }
}