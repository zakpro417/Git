#include <Arduino.h>
#include <WiFi.h>

const char* ssid = "ESP32-AP";
const char* password = "12345678";

WiFiServer server(80);
bool ledState = false;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Access Point...");

  // Set ESP32 as Access Point
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  server.begin();
  Serial.println("Server started");
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  Serial.println("New client");
  delay(10);

  // Read the first line of the request
  String request = client.readStringUntil('\n');
  Serial.println(request);

  client.flush();

  // Parse the request
  if (request.indexOf("/on") > 0) {
    ledState = true;
    Serial.println("LED ON");
  } else if (request.indexOf("/off") > 0) {
    ledState = false;
    Serial.println("LED OFF");
  }

  // Generate HTML response
  String s = "<!DOCTYPE html><html><head>";
  s += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  s += "<style>body{font-family:Arial;text-align:center;margin-top:50px;}";
  s += "button{padding:10px 25px;font-size:18px;margin:5px;cursor:pointer;}</style>";
  s += "</head><body><h1>ESP32 Access Point</h1>";
  s += "<p>IP адрес: ";
  s += IP.toString();
  s += "</p>";
  s += "<a href='/on'><button>Включить светодиод</button></a>";
  s += "<a href='/off'><button>Выключить светодиод</button></a>";
  s += "</body></html>";

  // Send the response
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();
  client.print(s);
  client.stop();
}