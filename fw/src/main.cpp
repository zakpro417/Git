#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

const char* AP_SSID = "ESP32-AP";
const char* AP_PASS = "12345678";
WiFiServer server(80);

bool ledOn = false;
uint8_t brightness = 80;
static Adafruit_NeoPixel* strip = nullptr;

void applyLed() {
  if (!strip) return;
  if (ledOn) {
    strip->setPixelColor(0, strip->Color(brightness, brightness, brightness));
  } else {
    strip->setPixelColor(0, 0);
  }
  strip->show();
}

void detectLedPin() {
  int candidates[] = {48, 38, 21, 47, 45, 46};
  for (int pin : candidates) {
    strip = new Adafruit_NeoPixel(1, (uint8_t)pin, NEO_GRB + NEO_KHZ800);
    strip->begin();
    strip->setBrightness(80);
    strip->setPixelColor(0, strip->Color(0, 0, 80));
    strip->show();
    delay(200);
    strip->setPixelColor(0, 0);
    strip->show();
    delay(200);
  }
  // используем GPIO48 по умолчанию
  delete strip;
  strip = new Adafruit_NeoPixel(1, 48, NEO_GRB + NEO_KHZ800);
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
}

void loop() {
  WiFiClient c = server.available();
  if (c) {
    String req = c.readStringUntil('\n');
    while (c.available()) c.read();
    if (req.indexOf("/on") >= 0) { ledOn = true; applyLed(); Serial.println("ON"); }
    if (req.indexOf("/off") >= 0) { ledOn = false; applyLed(); Serial.println("OFF"); }
    String html = R"=====(<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>ESP32</title><style>*{margin:0;padding:0;box-sizing:border-box}body{font-family:sans-serif;background:radial-gradient(#222,#111);color:#eee;min-height:100vh;display:flex;align-items:center;justify-content:center}.card{background:rgba(255,255,255,.1);backdrop-filter:blur(10px);border-radius:20px;padding:30px;text-align:center;width:300px}h1{font-size:24px;margin-bottom:20px}.btn{display:block;padding:15px;margin:10px 0;border-radius:12px;text-decoration:none;font-size:20px;color:#fff}a.btn_on{background:#4caf50}a.btn_off{background:#f44336}.ip{margin-top:20px;font-size:14px;color:#aaa}</style></head><body><div class='card'><h1>ESP32 LED</h1><a class='btn btn_on' href='/on'>Включить</a><a class='btn btn_off' href='/off'>Выключить</a><div class='ip'>IP: )=====";
    html += WiFi.softAPIP().toString();
    html += "</div></div></body></html>";
    c.print("HTTP/1.1 200 OK\r\nContent-Type:text/html;charset=utf-8\r\nConnection:close\r\n\r\n");
    c.print(html);
    c.stop();
  }
}