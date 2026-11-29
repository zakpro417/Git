#include <Arduino.h>
#include <WiFi.h>

const char* AP_SSID = "ESP32-AP";
const char* AP_PASS = "12345678";

WiFiServer server(80);
bool ledState = false;

void setup() {
  Serial.begin(115200);
  delay(300);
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
    if (req.indexOf("/on") > 0) { ledState = true; Serial.println("ON"); }
    if (req.indexOf("/off") > 0) { ledState = false; Serial.println("OFF"); }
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
.ip{display:inline-block;margin-top:16px;padding:10px 22px;
background:rgba(255,255,255,.07);border-radius:40px;border:1px solid rgba(255,255,255,.1);
font-size:14px;color:#b0caf5}
</style></head>
<body><div class="box"><h1>⚡ ESP32 Панель</h1>
<div class="card">
<a class="btn" href="/on">🟢 Включить LED</a>
<a class="btn" href="/off">🔴 Выключить LED</a>
<div class="ip">IP: 192.168.4.1</div>
</div></div></body></html>
)=====";
    html.replace("192.168.4.1", WiFi.softAPIP().toString());
    c.print("HTTP/1.1 200 OK\r\nContent-Type:text/html;charset=utf-8\r\nConnection:close\r\n\r\n");
    c.print(html);
    c.stop();
  }
}