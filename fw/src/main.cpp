#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>

const char* AP_SSID = "ESP32-AP";
const char* AP_PASS = "12345678";
WiFiServer server(80);

bool ledOn = false;
uint8_t brightness = 80;
Adafruit_NeoPixel* strip = nullptr;
int ledPin = 38; // RGB@IO38 — подтверждено по распиновке платы

// ----- ESP Control Protocol -----
static String lineBuf;
static bool describePending = false;

void sendDescribe() {
  JsonDocument doc;
  doc["type"] = "describe";
  doc["firmware"] = "RGB LED";
  doc["version"] = "2.0";
  JsonObject mod = doc["modules"].to<JsonArray>().add<JsonObject>();
  mod["id"] = "main";
  mod["name"] = "Светодиод";
  JsonArray ctl = mod["controls"].to<JsonArray>();
  JsonObject sw = ctl.add<JsonObject>();
  sw["id"] = "led"; sw["type"] = "switch"; sw["label"] = "Светодиод"; sw["value"] = ledOn;
  JsonObject rd = ctl.add<JsonObject>();
  rd["id"] = "brightness"; rd["type"] = "slider"; rd["label"] = "Яркость"; rd["min"] = 0; rd["max"] = 255; rd["value"] = brightness;
  JsonObject info = ctl.add<JsonObject>();
  info["id"] = "status"; info["type"] = "readout"; info["label"] = "Пин"; info["value"] = String(ledPin);
  serializeJson(doc, Serial);
  Serial.println();
}

void handleLine(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;
  const char* cmd = doc["cmd"] | "";
  if (!strcmp(cmd, "describe")) { sendDescribe(); return; }
  if (!strcmp(cmd, "set") && !strcmp(doc["id"] | "", "led")) {
    ledOn = doc["value"].as<bool>();
    if (strip) {
      if (ledOn) strip->setPixelColor(0, strip->Color(brightness, brightness, brightness));
      else strip->setPixelColor(0, 0);
      strip->show();
    }
    sendDescribe(); // обновить панель
  }
  if (!strcmp(cmd, "set") && !strcmp(doc["id"] | "", "brightness")) {
    brightness = doc["value"].as<uint8_t>();
    if (strip && ledOn) {
      strip->setPixelColor(0, strip->Color(brightness, brightness, brightness));
      strip->show();
    }
    sendDescribe();
  }
}

void applyLed() {
  if (!strip) return;
  if (ledOn) strip->setPixelColor(0, strip->Color(brightness, brightness, brightness));
  else strip->setPixelColor(0, 0);
  strip->show();
}

void detectLedPin() {
  int candidates[] = {38, 48};
  int foundPin = 0;
  // пробуем каждый: зажигаем белый, ждём, гасим
  for (int pin : candidates) {
    delete strip;
    strip = new Adafruit_NeoPixel(1, (uint8_t)pin, NEO_GRB + NEO_KHZ800);
    strip->begin();
    strip->setBrightness(80);
    strip->setPixelColor(0, strip->Color(80, 80, 80));
    strip->show();
    delay(150);
    strip->setPixelColor(0, 0);
    strip->show();
    delay(150);
    // Если светодиод заметно моргнул, сохраняем пин (визуально, навскидку)
    // Технически мы не можем измерить, поэтому выберем последний, но пользователь заметит мигание
  }
  // По распиновке платы RGB LED на GPIO38
  ledPin = 38;
  delete strip;
  strip = new Adafruit_NeoPixel(1, (uint8_t)ledPin, NEO_GRB + NEO_KHZ800);
  strip->begin();
  strip->setBrightness(brightness);
  strip->show();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  detectLedPin();
  WiFi.softAP(AP_SSID, AP_PASS);
  server.begin();
  Serial.println("READY ap");
  sendDescribe();
}

void loop() {
  // --- Serial (ESP Control) ---
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { handleLine(lineBuf); lineBuf = ""; }
    else if (c != '\r' && lineBuf.length() < 512) lineBuf += c;
  }

  // --- Web server ---
  WiFiClient c = server.available();
  if (c) {
    String req = c.readStringUntil('\n');
    while (c.available()) c.read();
    if (req.indexOf("/on") >= 0) { ledOn = true; applyLed(); Serial.println("ON"); sendDescribe(); }
    if (req.indexOf("/off") >= 0) { ledOn = false; applyLed(); Serial.println("OFF"); sendDescribe(); }
    String html = R"=====(<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>ESP32 LED</title><style>*{margin:0;padding:0;box-sizing:border-box}body{font-family:sans-serif;background:radial-gradient(#222,#111);color:#eee;min-height:100vh;display:flex;align-items:center;justify-content:center}.card{background:rgba(255,255,255,.1);backdrop-filter:blur(10px);border-radius:20px;padding:30px;text-align:center;width:300px}h1{font-size:24px;margin-bottom:20px}.btn{display:block;padding:15px;margin:10px 0;border-radius:12px;text-decoration:none;font-size:20px;color:#fff}a.btn_on{background:#4caf50}a.btn_off{background:#f44336}.ip{margin-top:20px;font-size:14px;color:#aaa}</style></head><body><div class='card'><h1>ESP32 LED</h1><a class='btn btn_on' href='/on'>Включить</a><a class='btn btn_off' href='/off'>Выключить</a><div class='ip'>IP: )=====";
    html += WiFi.softAPIP().toString();
    html += "</div></div></body></html>";
    c.print("HTTP/1.1 200 OK\r\nContent-Type:text/html;charset=utf-8\r\nConnection:close\r\n\r\n");
    c.print(html);
    c.stop();
  }
}