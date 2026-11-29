#include <Arduino.h>
#include <WiFi.h>

const char* AP_SSID = "ESP32-AP";
const char* AP_PASS = "12345678";

WiFiServer server(80);

// RGB LED WS2812 — оба возможных пина для ESP32-S3 DevKitC-1
#define LED_PIN_1 48
#define LED_PIN_2 38

bool ledOn = false;
uint8_t brightness = 80; // 0..255, не полная яркость чтобы не жгло глаза

// Гамма-коррекция (sRGB -> логарифмическая шкала LED)
uint8_t gamma8(uint8_t x) {
  // таблица из FastLED
  static const uint8_t gamma[] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,
    1,1,1,1,2,2,2,2,2,2,3,3,3,3,3,4,
    4,4,4,5,5,5,5,6,6,6,7,7,7,8,8,8,
    9,9,10,10,10,11,11,12,12,13,13,14,14,15,15,16,
    16,17,18,18,19,20,21,21,22,23,23,24,25,26,27,27,
    28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,
    44,45,46,47,48,49,50,52,53,54,55,57,58,59,60,62,
    63,64,66,67,69,70,72,73,75,77,78,80,82,83,85,87,
    89,90,92,94,96,98,100,102,104,106,108,110,112,114,116,119,
    121,123,126,128,130,133,135,138,140,143,145,148,150,153,156,158,
    161,164,167,169,172,175,178,181,184,187,190,193,196,200,203,206,
    209,213,216,219,223,226,230,233,237,240,244,247,251,255,255,255
  };
  return gamma[x];
}

void setLed(bool on) {
  ledOn = on;
  uint8_t r=0, g=60, b=170; // сине-фиолетовый базовый цвет
  if (on) {
    r = gamma8((r * brightness) / 255);
    g = gamma8((g * brightness) / 255);
    b = gamma8((b * brightness) / 255);
  }
  neopixelWrite(LED_PIN_1, r, g, b);
  neopixelWrite(LED_PIN_2, r, g, b);
  Serial.print(on ? "ON" : "OFF");
  Serial.print("  r="); Serial.print(r);
  Serial.print(" g="); Serial.print(g);
  Serial.print(" b="); Serial.println(b);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  // выключаем LED на старте (нулевой сигнал)
  neopixelWrite(LED_PIN_1, 0, 0, 0);
  neopixelWrite(LED_PIN_2, 0, 0, 0);

  Serial.println("Starting AP...");
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("SSID: "); Serial.print(AP_SSID);
  Serial.print("  IP: "); Serial.println(WiFi.softAPIP());
  server.begin();
  Serial.println("READY ap");
}

void loop() {
  WiFiClient c = server.available();
  if (c) {
    String req = c.readStringUntil('\n');
    while (c.available()) c.read();
    bool changed = false;
    if (req.indexOf("/on") > 0) { setLed(true); changed = true; }
    if (req.indexOf("/off") > 0) { setLed(false); changed = true; }

    String html = R"=====(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Control</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,Segoe UI,sans-serif;
background:linear-gradient(145deg,#0d1b2a 0%,#1b3a4b 100%);
color:#e1ecf8;min-height:100vh;display:flex;align-items:center;justify-content:center}
.box{width:360px;max-width:100%;padding:24px}
h1{text-align:center;font-size:22px;font-weight:600;margin-bottom:16px;
background:linear-gradient(90deg,#50e3c2,#a3c2ff,#f5a8f7);
-webkit-background-clip:text;background-clip:text;color:transparent}
.card{background:rgba(255,255,255,.06);border:1px solid rgba(255,255,255,.1);
border-radius:20px;padding:24px 20px;backdrop-filter:blur(10px);
box-shadow:0 12px 32px rgba(0,0,0,.5);text-align:center}
.btn{display:inline-block;padding:12px 32px;margin:6px;font-size:16px;border:none;
border-radius:40px;cursor:pointer;color:#fff;font-weight:600;letter-spacing:.4px;
transition:.25s;text-decoration:none;background:linear-gradient(90deg,#2a9d8f,#3b82f6)}
.btn:hover{transform:scale(1.04);box-shadow:0 0 20px rgba(59,130,246,.5)}
.btn.on{background:linear-gradient(90deg,#22c55e,#16a34a)}
.btn.off{background:linear-gradient(90deg,#ef4444,#dc2626)}
.ip{display:inline-block;margin-top:16px;padding:10px 22px;
background:rgba(255,255,255,.07);border-radius:40px;border:1px solid rgba(255,255,255,.1);
font-size:14px;color:#b0caf5}
.status{margin-top:12px;font-size:14px;color:#94a3b8}
</style></head>
<body><div class="box"><h1>⚡ ESP32 LED</h1>
<div class="card">
<a class="btn on" href="/on">🟢 Включить</a>
<a class="btn off" href="/off">🔴 Выключить</a>
<div class="status">)=====";
    html += ledOn ? "LED: <span style='color:#22c55e'>● ВКЛ</span>" : "LED: <span style='color:#ef4444'>● ВЫКЛ</span>";
    html += R"=====(</div>
<div class="ip">IP: 192.168.4.1</div>
</div></div></body></html>
)=====";
    html.replace("192.168.4.1", WiFi.softAPIP().toString());
    c.print("HTTP/1.1 200 OK\r\nContent-Type:text/html;charset=utf-8\r\nConnection:close\r\n\r\n");
    c.print(html);
    c.stop();
  }
}