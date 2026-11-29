#include <Arduino.h>
#include <ArduinoJson.h>

static String lineBuf;
static bool powerOn = true;
static uint8_t brightness = 80;
static uint8_t colR = 0, colG = 128, colB = 255;
static unsigned long bootTime = 0;
static bool described = false;

static void applyColor(const char* hex) {
  if (!hex || hex[0] != '#') return;
  uint32_t v = strtoul(hex + 1, NULL, 16);
  colR = (v >> 16) & 0xFF;
  colG = (v >> 8) & 0xFF;
  colB = v & 0xFF;
}

static void showLed() {
  uint8_t k = powerOn ? brightness : 0;
  uint8_t r = (uint8_t)(colR * k / 100);
  uint8_t g = (uint8_t)(colG * k / 100);
  uint8_t b = (uint8_t)(colB * k / 100);
  neopixelWrite(48, r, g, b);
  neopixelWrite(38, r, g, b);
}

static void sendDescribe() {
  JsonDocument doc;
  doc["type"] = "describe";
  doc["firmware"] = "Onboard RGB LED";
  doc["version"] = "1.0";
  JsonObject mod = doc["modules"].to<JsonArray>().add<JsonObject>();
  mod["id"] = "led";
  mod["name"] = "Onboard LED";
  JsonArray ctl = mod["controls"].to<JsonArray>();
  JsonObject sw = ctl.add<JsonObject>();
  sw["id"] = "power"; sw["type"] = "switch"; sw["label"] = "Power"; sw["value"] = powerOn;
  JsonObject col = ctl.add<JsonObject>();
  col["id"] = "color"; col["type"] = "color"; col["label"] = "Color";
  char hex[8];
  snprintf(hex, sizeof(hex), "#%02X%02X%02X", colR, colG, colB);
  col["value"] = hex;
  JsonObject br = ctl.add<JsonObject>();
  br["id"] = "brightness"; br["type"] = "slider"; br["label"] = "Brightness";
  br["min"] = 0; br["max"] = 100; br["value"] = brightness;
  JsonObject tst = ctl.add<JsonObject>();
  tst["id"] = "test"; tst["type"] = "button"; tst["label"] = "Test blink";
  serializeJson(doc, Serial);
  Serial.println();
}

static void handleLine(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;
  const char* cmd = doc["cmd"] | "";
  if (!strcmp(cmd, "describe")) { sendDescribe(); return; }
  if (!strcmp(cmd, "set")) {
    const char* id = doc["id"] | "";
    if (!strcmp(id, "power")) { powerOn = doc["value"].as<bool>(); }
    else if (!strcmp(id, "brightness")) { brightness = (uint8_t)constrain(doc["value"].as<int>(), 0, 100); }
    else if (!strcmp(id, "color")) { applyColor(doc["value"].as<const char*>()); }
    showLed();
    sendDescribe();
    return;
  }
  if (!strcmp(cmd, "press")) {
    const char* id = doc["id"] | "";
    if (!strcmp(id, "test")) {
      for (int i = 0; i < 3; i++) {
        neopixelWrite(48, 255, 255, 255);
        neopixelWrite(38, 255, 255, 255);
        delay(150);
        showLed();
        delay(150);
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  bootTime = millis();
  showLed();
}

void loop() {
  if (!described && millis() - bootTime > 1500) {
    described = true;
    sendDescribe();
  }
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { handleLine(lineBuf); lineBuf = ""; }
    else if (c != '\r' && lineBuf.length() < 512) lineBuf += c;
  }
}