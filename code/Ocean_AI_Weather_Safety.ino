#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Pin Definitions (from Chapter 4 Architecture)
#define DHTPIN 4          // DHT11 Data pin -> GPIO 4
#define DHTTYPE DHT11
#define RAIN_PIN 34       // Rain Sensor Analog/Digital -> GPIO 34
#define RAD_PIN 35        // Radiation Diode Analog -> GPIO 35
// I2C LCD uses default ESP32 pins: SDA -> GPIO 21, SCL -> GPIO 22

// Wi-Fi & Cloud (ThingSpeak) Credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverName = "http://api.thingspeak.com/update";
String apiKey = "YOUR_THINGSPEAK_WRITE_API_KEY";

// Thresholds for Alerts
const int RAIN_THRESHOLD = 2500;   // Lower analog value = wetter sensor (0-4095)
const int RAD_THRESHOLD = 2000;    // Analog threshold for elevated radiation

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long lastCloudUpload = 0;
const unsigned long cloudInterval = 15000; // Upload to cloud every 15 seconds

void setup() {
  Serial.begin(115200);

  // Initialize I2C LCD
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Ocean AI System");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // Initialize Sensors
  dht.begin();
  pinMode(RAIN_PIN, INPUT);
  pinMode(RAD_PIN, INPUT);

  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("WiFi Connected");
  } else {
    lcd.print("Offline Mode");
  }
  delay(1500);
}

void loop() {
  // 1. Read Sensor Data
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  int rainRaw = analogRead(RAIN_PIN);
  int radRaw = analogRead(RAD_PIN);

  // 2. Error Handling for DHT11
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("DHT11 Error!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DHT11 Error!");
    lcd.setCursor(0, 1);
    lcd.print("Check Sensor");
    delay(2000);
    return;
  }

  // 3. Process Rain & Radiation Status
  bool isRaining = (rainRaw < RAIN_THRESHOLD);
  bool highRad = (radRaw > RAD_THRESHOLD);

  String rainStatus = isRaining ? "Yes" : "No ";
  String radStatus = highRad ? "High" : "Low ";

  // 4. Display Live Readings on 16x2 LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:" + String((int)temperature) + "C H:" + String((int)humidity) + "%");

  lcd.setCursor(0, 1);
  if (isRaining || highRad) {
    lcd.print("ALERT! R:" + rainStatus + " D:" + radStatus);
  } else {
    lcd.print("Rain:" + rainStatus + " Rad:" + radStatus);
  }

  // 5. Log to Serial Monitor
  Serial.printf("Temp: %.1fC | Hum: %.1f%% | Rain: %s (%d) | Rad: %s (%d)\n",
                temperature, humidity, rainStatus.c_str(), rainRaw, radStatus.c_str(), radRaw);

  // 6. Upload to Cloud (ThingSpeak) over Wi-Fi
  if (WiFi.status() == WL_CONNECTED && (millis() - lastCloudUpload >= cloudInterval)) {
    sendToCloud(temperature, humidity, isRaining ? 1 : 0, radRaw);
    lastCloudUpload = millis();
  }

  // 2-second sampling interval
  delay(2000);
}

void sendToCloud(float temp, float hum, int rain, int rad) {
  HTTPClient http;
  String url = String(serverName) + "?api_key=" + apiKey +
               "&field1=" + String(temp, 1) +
               "&field2=" + String(hum, 1) +
               "&field3=" + String(rain) +
               "&field4=" + String(rad);

  http.begin(url);
  int httpResponseCode = http.GET();
  if (httpResponseCode > 0) {
    Serial.println("Cloud Upload OK: " + String(httpResponseCode));
  } else {
    Serial.println("Cloud Upload Failed");
  }
  http.end();
}