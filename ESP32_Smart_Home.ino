/*
 * ESP32 Smart Home
 * Web dashboard to control an LED and a fan through relays,
 * with DHT11 temperature/humidity shown on the web page and an OLED.
 *
 * Board: ESP32
 *
 * Libraries (install from Arduino Library Manager):
 *   - DHT sensor library for ESPx (DHTesp)
 *   - Adafruit GFX Library
 *   - Adafruit SSD1306
 *
 * Wiring:
 *   LED relay IN -> GPIO 23
 *   Fan relay IN -> GPIO 25
 *   DHT11 DATA   -> GPIO 18
 *   OLED SDA     -> GPIO 21
 *   OLED SCL     -> GPIO 22
 *
 * Usage: connect to the Wi-Fi network below, then open the IP address
 * printed on the Serial Monitor (115200 baud), usually 192.168.4.1
 */

#include <WiFi.h>
#include <WebServer.h>
#include "DHTesp.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- PIN CONNECTIONS ----------
#define LED_RELAY 23
#define FAN_RELAY 25
#define DHT_PIN 18

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// ---------- WIFI ----------
// Change these before using the project
const char* ssid = "ECE_SmartHome";
const char* password = "12345678";

// ---------- OBJECTS ----------
WebServer server(80);
DHTesp dht;
Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

// ---------- STATUS ----------
bool ledState = false;
bool fanState = false;

float temperature = 0;
float humidity = 0;

unsigned long lastSensorRead = 0;

// Relay assumed active LOW
void setRelay(int pin, bool state) {
  digitalWrite(pin, state ? LOW : HIGH);
}

// ---------- OLED ----------
void updateOLED() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("SMART HOME");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setCursor(0, 18);
  display.print("Temperature: ");
  if (isnan(temperature)) {
    display.println("--");
  } else {
    display.print(temperature, 1);
    display.println(" C");
  }

  display.setCursor(0, 30);
  display.print("Humidity: ");
  if (isnan(humidity)) {
    display.println("--");
  } else {
    display.print(humidity, 1);
    display.println(" %");
  }

  display.setCursor(0, 44);
  display.print("LED: ");
  display.println(ledState ? "ON" : "OFF");

  display.setCursor(68, 44);
  display.print("FAN: ");
  display.println(fanState ? "ON" : "OFF");

  display.display();
}

// ---------- DASHBOARD ----------
void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Home</title>
<style>
body {
  font-family: Arial;
  text-align: center;
  background: #eef2f7;
  padding: 15px;
}
.card {
  background: white;
  padding: 20px;
  margin: 15px auto;
  max-width: 350px;
  border-radius: 15px;
  box-shadow: 0 2px 8px #bbb;
}
button {
  padding: 14px 22px;
  margin: 7px;
  border: none;
  border-radius: 8px;
  color: white;
  font-size: 16px;
  background: #1769aa;
}
h1 { color: #1769aa; }
</style>
</head>
<body>

<h1>ESP32 SMART HOME</h1>

<div class="card">
<h2>Temperature</h2>
<h2 id="temp">-- C</h2>
<h3>Humidity: <span id="hum">--</span> %</h3>
</div>

<div class="card">
<h2>LED Control</h2>
<button onclick="control('led','on')">LED ON</button>
<button onclick="control('led','off')">LED OFF</button>
<p>Status: <span id="led">OFF</span></p>
</div>

<div class="card">
<h2>Fan Control</h2>
<button onclick="control('fan','on')">FAN ON</button>
<button onclick="control('fan','off')">FAN OFF</button>
<p>Status: <span id="fan">OFF</span></p>
</div>

<script>
function control(device, state) {
  fetch('/control?device=' + device + '&state=' + state)
    .then(() => updateStatus());
}

function updateStatus() {
  fetch('/status')
    .then(response => response.json())
    .then(data => {
      document.getElementById('led').innerText = data.led;
      document.getElementById('fan').innerText = data.fan;
      document.getElementById('temp').innerText = data.temp + ' C';
      document.getElementById('hum').innerText = data.humidity;
    });
}

setInterval(updateStatus, 2000);
updateStatus();
</script>

</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

// ---------- CONTROL ----------
void handleControl() {
  String device = server.arg("device");
  String state = server.arg("state");

  if (state != "on" && state != "off") {
    server.send(400, "text/plain", "Invalid state");
    return;
  }

  bool turnOn = (state == "on");

  if (device == "led") {
    ledState = turnOn;
    setRelay(LED_RELAY, ledState);
  }
  else if (device == "fan") {
    fanState = turnOn;
    setRelay(FAN_RELAY, fanState);
  }
  else {
    server.send(400, "text/plain", "Invalid device");
    return;
  }

  updateOLED();
  server.send(200, "text/plain", "OK");
}

// ---------- STATUS ----------
void handleStatus() {
  String json = "{";
  json += "\"led\":\"" + String(ledState ? "ON" : "OFF") + "\",";
  json += "\"fan\":\"" + String(fanState ? "ON" : "OFF") + "\",";
  json += "\"temp\":\"" + String(temperature, 1) + "\",";
  json += "\"humidity\":\"" + String(humidity, 1) + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);

  // Set relay outputs OFF before starting
  digitalWrite(LED_RELAY, HIGH);
  digitalWrite(FAN_RELAY, HIGH);
  pinMode(LED_RELAY, OUTPUT);
  pinMode(FAN_RELAY, OUTPUT);

  setRelay(LED_RELAY, false);
  setRelay(FAN_RELAY, false);

  // Sensor
  dht.setup(DHT_PIN, DHTesp::DHT11);

  // OLED
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
  } else {
    updateOLED();
  }

  // Wi-Fi hotspot
  WiFi.softAP(ssid, password);

  Serial.println("WiFi Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Website routes
  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.on("/status", handleStatus);

  server.begin();
}

// ---------- LOOP ----------
void loop() {
  server.handleClient();

  if (millis() - lastSensorRead >= 2000) {
    lastSensorRead = millis();

    TempAndHumidity data = dht.getTempAndHumidity();

    if (!isnan(data.temperature) && !isnan(data.humidity)) {
      temperature = data.temperature;
      humidity = data.humidity;
    }

    updateOLED();
  }
}
