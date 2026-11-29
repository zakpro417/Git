#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>

const char* AP_SSID = "ESP32-AP";
const char* AP_PASS = "12345678";

WiFiServer server(80);

bool  ledOn   = false;
int   bright  = 160;
uint8_t cr = 0, cg = 170, cb = 255;

void applyLed() {
  uint8_t r = ledOn ? (uint8_t)((cr * bright) / 255) : 0;
  uint8_t g = ledOn ? (uint8_t)((cg * bright) / 255) : 0;
  uint8_t b = ledOn ? (uint8_t)((cb * bright) / 255) : 0;
  neopixelWrite(48, r, g, b);
  neopixelWrite(38, r, g, b);
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

void setColor(const String& hex) {
  if (hex.length() < 6) return;
  int r1 = hexVal(hex[0]), r2 = hexVal(hex[1]);
  int g1 = hexVal(hex[2]), g2 = hexVal(hex[3]);
  int b1 = hexVal(hex[4]), b2 = hexVal(hex[5]);
  if (r1 < 0 || r2 < 0 || g1 < 0 || g2 < 0 || b1 < 0 || b2 < 0) return;
  cr = r1 * 16 + r2;
  cg = g1 * 16 + g2;
  cb = b1 * 16 + b2;
}

String colorHex() {
  char buf[8];
  sprintf(buf, "#%02x%02x%02x", cr, cg, cb);
  return String(buf);
}

String getParam(const String& path, const String& key) {
  int q = path.indexOf('?');
  if (q < 0) return "";
  String qs = path.substring(q + 1);
  int start = 0;
  while (start < (int)qs.length()) {
    int amp = qs.indexOf('&', start);
    if (amp < 0) amp = qs.length();
    String pair = qs.substring(start, amp);
    int eq = pair.indexOf('=');
    if (eq > 0 && pair.substring(0, eq) == key) return pair.substring(eq + 1);
    start = amp + 1;
  }
  return "";
}

const char PAGE[] PROGMEM = R"raw(<!DOCTYPE html><html lang="ru"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Control</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{min-height:100vh;font-family:-apple-system,Segoe UI,Roboto,Arial,sans-serif;
background:radial-gradient(circle at 20% 0%,#1b2a4a 0%,#0b1020 55%,#05070d 100%);
color:#e8eefc;display:flex;align-items:center;justify-content:center;padding:20px}
.wrap{width:100%;max-width:420px}
.head{text-align:center;margin-bottom:22px}
.head h1{font-size:26px;font-weight:700;letter-spacing:.5px;
background:linear-gradient(90deg,#63e6ff,#9b7bff 60%,#ff7bd1);
-webkit-background-clip:text;background-clip:text;color:transparent}
.head p{margin-top:6px;font-size:13px;color:#8fa0c0}
.card{background:rgba(255,255,255,.055);border:1px solid rgba(255,255,255,.09);
border-radius:20px;padding:20px;backdrop-filter:blur(12px);
box-shadow:0 18px 44px rgba(0,0,0,.45);margin-bottom:16px}
.row{display:flex;align-items:center;justify-content:space-between;margin-bottom:18px}
.row:last-child{margin-bottom:0}
label{font-size:14px;color:#a9b8d4}
.sw{position:relative;width:62px;height:34px;border-radius:20px;background:#26314a;
cursor:pointer;transition:.28s;border:1px solid rgba(255,255,255,.08)}
.sw.on{background:linear-gradient(90deg,#33d6a6,#27b4ff);box-shadow:0 0 18px rgba(45,200,255,.45)}
.sw i{position:absolute;top:3px;left:3px;width:26px;height:26px;border-radius:50%;
background:#fff;transition:.28s;box-shadow:0 2px 6px rgba(0,0,0,.35)}
.sw.on i{left:31px}
input[type=range]{-webkit-appearance:none;width:100%;height:6px;border-radius:6px;
background:linear-gradient(90deg,#27b4ff,#9b7bff);outline:none;margin-top:12px}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:22px;height:22px;border-radius:50%;
background:#fff;border:3px solid #27b4ff;box-shadow:0 0 12px rgba(39,180,255,.7);cursor:pointer}
input[type=color]{width:100%;height:46px;border:none;border-radius:12px;background:transparent;cursor:pointer}
.chips{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.chip{background:rgba(255,255,255,.04);border:1px solid rgba(255,255,255,.07);
border-radius:14px;padding:12px}
.chip span{display:block;font-size:11px;text-transform:uppercase;letter-spacing:1px;color:#7d8dab;margin-bottom:6px}
.chip b{font-size:15px;color:#dff1ff;font-weight:600}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;margin-right:7px;background:#5a6a8a}
.dot.live{background:#33ffb0;box-shadow:0 0 10px #33ffb0}
</style></head><body><div class="wrap">
<div class="head"><h1>ESP32 Control</h1><p>Точка доступа &middot; Wi-Fi панель</p></div>
<div class="card">
<div class="row"><label>Питание</label><div class="sw" id="pw" onclick="toggle()"><i></i></div></div>
<div class="row" style="display:block"><label>Яркость: <b id="bv">%BRIGHT%</b></label>
<input type="range" id="br" min="0" max="255" value="%BRIGHT%" oninput="setB(this.value)"></div>
<div class="row" style="display:block"><label>Цвет</label>
<input type="color" id="cl" value="%COLOR%" oninput="setC(this.value)"></div>
</div>
<div class="card"><div class="chips">
<div class="chip"><span>IP</span><b>%IP%</b></div>
<div class="chip"><span>Статус</span><b><i class="dot" id="dt"></i><span id="st">—</span></b></div>
<div class="chip"><span>Время работы</span><b id="up">—</b></div>
<div class="chip"><span>Клиенты</span><b id="cl2">—</b></div>
</div></div></div>
<script>
let busy=false;
async function api(p){const r=await fetch(p,{cache:'no-store'});return await r.json();}
function paint(j){
 document.getElementById('pw').className='sw'+(j.on?' on':'');
 document.getElementById('br').value=j.bright;
 document.getElementById('cl').value=j.color;
 document.getElementById('bv').textContent=j.bright;
 document.getElementById('up').textContent=j.uptime+' с';
 document.getElementById('cl2').textContent=j.clients;
 document.getElementById('st').textContent=j.on?'Включено':'Выключено';
 document.getElementById('dt').className='dot'+(j.on?' live':'');
}
async function toggle(){if(busy)return;busy=true;paint(await api('/api/set?power='+(document.getElementById('pw').className.indexOf('on')<0?1:0)));busy=false;}
let t1,t2;
function setB(v){document.getElementById('bv').textContent=v;clearTimeout(t1);t1=setTimeout(async()=>paint(await api('/api/set?b='+v)),120);}
function setC(v){clearTimeout(t2);t2=setTimeout(async()=>paint(await api('/api/set?c='+v.substring(1))),150);}
setInterval(async()=>{if(!busy)paint(await api('/api/state'));},2500);
api('/api/state').then(paint);
</script></body></html>)raw";

String stateJson() {
  JsonDocument doc;
  doc["on"] = ledOn;
  doc["bright"] = bright;
  doc["color"] = colorHex();
  doc["uptime"] = (unsigned long)(millis() / 1000);
  doc["clients"] = WiFi.softAPgetStationNum();
  String out;
  serializeJson(doc, out);
  return out;
}

String buildPage() {
  String html = FPSTR(PAGE);
  html.replace("%BRIGHT%", String(bright));
  html.replace("%COLOR%", colorHex());
  html.replace("%IP%", WiFi.softAPIP().toString());
  return html;
}

void sendJson(WiFiClient& c, const String& body) {
  c.print("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
  c.print(body);
  c.stop();
}

void handleClient(WiFiClient& c) {
  unsigned long t0 = millis();
  while (!c.available() && millis() - t0 < 800) delay(2);
  if (!c.available()) { c.stop(); return; }

  String req = c.readStringUntil('\n');
  delay(5);
  while (c.available()) c.read();

  int s1 = req.indexOf(' ');
  int s2 = req.indexOf(' ', s1 + 1);
  if (s1 < 0) { c.stop(); return; }
  String path = (s2 > 0) ? req.substring(s1 + 1, s2) : req.substring(s1 + 1);
  path.trim();

  if (path.startsWith("/api/set")) {
    String p = getParam(path, "power");
    if (p.length()) ledOn = (p == "1" || p == "true");
    String b = getParam(path, "b");
    if (b.length()) bright = constrain(b.toInt(), 0, 255);
    String col = getParam(path, "c");
    if (col.length()) setColor(col);
    applyLed();
    sendJson(c, stateJson());
    return;
  }

  if (path.startsWith("/api/state")) {
    sendJson(c, stateJson());
    return;
  }

  if (path.startsWith("/on")) { ledOn = true; applyLed(); }
  if (path.startsWith("/off")) { ledOn = false; applyLed(); }

  String html = buildPage();
  c.print("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
  c.print(html);
  c.stop();
  Serial.println("GET " + path);
}

void sendDescribe() {
  JsonDocument doc;
  doc["type"] = "describe";
  doc["firmware"] = "ESP32 Wi-Fi Panel";
  doc["version"] = "2.0";
  JsonObject mod = doc["modules"].to<JsonArray>().add<JsonObject>();
  mod["id"] = "web";
  mod["name"] = "Wi-Fi Panel";
  JsonArray ctl = mod["controls"].to<JsonArray>();
  JsonObject a = ctl.add<JsonObject>();
  a["id"] = "power"; a["type"] = "switch"; a["label"] = "Power"; a["value"] = ledOn;
  JsonObject b = ctl.add<JsonObject>();
  b["id"] = "bright"; b["type"] = "slider"; b["label"] = "Brightness"; b["min"] = 0; b["max"] = 255; b["value"] = bright;
  JsonObject d = ctl.add<JsonObject>();
  d["id"] = "color"; d["type"] = "color"; d["label"] = "Color"; d["value"] = colorHex();
  JsonObject e = ctl.add<JsonObject>();
  e["id"] = "ip"; e["type"] = "readout"; e["label"] = "AP IP"; e["value"] = WiFi.softAPIP().toString();
  serializeJson(doc, Serial);
  Serial.println();
}

static String lineBuf;
void handleSerialLine(const String& line) {
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;
  const char* cmd = doc["cmd"] | "";
  if (!strcmp(cmd, "describe")) { sendDescribe(); return; }
  if (!strcmp(cmd, "set")) {
    const char* id = doc["id"] | "";
    if (!strcmp(id, "power")) ledOn = doc["value"].as<bool>();
    else if (!strcmp(id, "bright")) bright = constrain(doc["value"].as<int>(), 0, 255);
    else if (!strcmp(id, "color")) setColor(String(doc["value"].as<const char*>()).substring(1));
    applyLed();
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  applyLed();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP: "); Serial.print(AP_SSID);
  Serial.print(" pass: "); Serial.println(AP_PASS);
  Serial.print("Open http://"); Serial.println(WiFi.softAPIP());

  server.begin();
  server.setNoDelay(true);
  Serial.println("READY webpanel");
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n') { handleSerialLine(lineBuf); lineBuf = ""; }
    else if (ch != '\r' && lineBuf.length() < 400) lineBuf += ch;
  }

  WiFiClient client = server.available();
  if (client) handleClient(client);
}