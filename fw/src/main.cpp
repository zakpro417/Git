#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>

const char* AP_SSID = "ESP32-AP";
const char* AP_PASS = "12345678";
WiFiServer server(80);

bool ledOn = false;
uint8_t brightness = 80;
static String lineBuf;

// Светодиод через встроенный RMT-драйвер ядра (не конфликтует с WiFi).
// На этой плате RGB LED на GPIO38, на части ревизий — GPIO48: пишем в оба.
void applyLed() {
  uint8_t v = ledOn ? brightness : 0;
  neopixelWrite(38, v, v, v);
  neopixelWrite(48, v, v, v);
}

void sendDescribe() {
  JsonDocument doc;
  doc["type"] = "describe";
  doc["firmware"] = "RGB LED";
  doc["version"] = "3.0";
  JsonObject mod = doc["modules"].to<JsonArray>().add<JsonObject>();
  mod["id"] = "main";
  mod["name"] = "Светодиод";
  JsonArray ctl = mod["controls"].to<JsonArray>();
  JsonObject sw = ctl.add<JsonObject>();
  sw["id"] = "led"; sw["type"] = "switch"; sw["label"] = "Светодиод"; sw["value"] = ledOn;
  JsonObject rd = ctl.add<JsonObject>();
  rd["id"] = "brightness"; rd["type"] = "slider"; rd["label"] = "Яркость"; rd["min"] = 0; rd["max"] = 255; rd["value"] = brightness;
  JsonObject info = ctl.add<JsonObject>();
  info["id"] = "status"; info["type"] = "readout"; info["label"] = "Пины"; info["value"] = "38+48 RMT";
  serializeJson(doc, Serial);
  Serial.println();
}

void handleLine(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;
  const char* cmd = doc["cmd"] | "";
  if (!strcmp(cmd, "describe")) { sendDescribe(); return; }
  if (!strcmp(cmd, "set") && !strcmp(doc["module"] | "", "main")) {
    if (!strcmp(doc["id"] | "", "led")) { ledOn = doc["value"].as<bool>(); applyLed(); }
    if (!strcmp(doc["id"] | "", "brightness")) { brightness = doc["value"].as<int>(); if (ledOn) applyLed(); }
  }
}

void handleWeb() {
  WiFiClient c = server.available();
  if (!c) return;
  String req = "";
  uint32_t t0 = millis();
  while (c.connected() && millis() - t0 < 2000) {
    if (c.available()) {
      char ch = c.read();
      req += ch;
      if (req.endsWith("\r\n\r\n")) break;
    }
  }
  if (req.indexOf("/on") >= 0) { ledOn = true; applyLed(); }
  if (req.indexOf("/off") >= 0) { ledOn = false; applyLed(); }
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><style>body{font-family:sans-serif;background:#111;color:#eee;text-align:center;padding-top:60px}.btn{display:inline-block;margin:10px;padding:20px 40px;font-size:22px;border-radius:12px;text-decoration:none}.on{background:#2a2}.off{background:#a22}</style></head><body><h1>RGB LED</h1><a class='btn on' href='/on'>Включить</a><a class='btn off' href='/off'>Выключить</a></body></html>";
  c.print("HTTP/1.1 200 OK\r\nContent-Type:text/html;charset=utf-8\r\nConnection:close\r\n\r\n");
  c.print(html);
  c.stop();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("READY ap");
  // индикатор при старте: 3 коротких синих вспышки — видно сразу после сброса
  for (int i = 0; i < 3; i++) {
    neopixelWrite(38, 0, 0, 120);
    neopixelWrite(48, 0, 0, 120);
    delay(150);
    neopixelWrite(38, 0, 0, 0);
    neopixelWrite(48, 0, 0, 0);
    delay(150);
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  server.begin();
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
  applyLed();
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { handleLine(lineBuf); lineBuf = ""; }
    else if (c != '\r' && lineBuf.length() < 512) lineBuf += c;
  }
  handleWeb();
}